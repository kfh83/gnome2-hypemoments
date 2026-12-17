/* GNOME 2.10 Display Preferences — XRandR 1.2+ multi-monitor support
 *
 * Modeled after GNOME 2.24-2.32 gnome-display-properties with
 * ~/.config/monitors.xml persistence compatible with gnome-session.
 */

#include <config.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <cairo.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <X11/extensions/Xrandr.h>

#include "capplet-util.h"

#define REVERT_COUNT 20

typedef struct {
  RRMode id;
  int width;
  int height;
  int rate;
} ModeEntry;

typedef struct {
  RROutput id;
  char *name;

  gboolean enabled;
  int x;
  int y;
  int width;
  int height;
  int rate;
  RRMode mode;
  Rotation rotation;
  Rotation supported_rotations;
  gboolean primary;

  RRCrtc current_crtc;
  RRCrtc *possible_crtcs;
  int n_crtcs;

  ModeEntry *modes;
  int n_modes;

  /* Assigned during apply */
  RRCrtc assigned_crtc;

  /* Canvas hit-test rect (in drawing-area pixels) */
  GdkRectangle canvas_rect;
} OutputItem;

typedef struct {
  RRCrtc id;
  RRMode mode;
  int x;
  int y;
  Rotation rotation;
  RROutput *outputs;
  int n_outputs;
} CrtcSnapshot;

typedef struct {
  int screen_width;
  int screen_height;
  int screen_mm_width;
  int screen_mm_height;
  RROutput primary;
  CrtcSnapshot *crtcs;
  int n_crtcs;
} RandrSnapshot;

typedef struct {
  GdkDisplay *display;
  Display *xdisplay;
  GdkScreen *screen;
  Window xroot;
  int rr_major;
  int rr_minor;

  int min_screen_w;
  int min_screen_h;
  int max_screen_w;
  int max_screen_h;

  OutputItem *outputs;
  int n_outputs;
  int selected;
  gboolean clone;

  /* Widgets */
  GtkWidget *dialog;
  GtkWidget *canvas;
  GtkWidget *clone_check;
  GtkWidget *output_frame;
  GtkWidget *enable_check;
  GtkWidget *resolution_combo;
  GtkWidget *rate_combo;
  GtkWidget *rotation_combo;
  GtkWidget *primary_check;

  /* Combo backing data for currently selected output */
  GArray *res_widths;
  GArray *res_heights;
  GArray *rate_values;
  GArray *rot_values;

  gboolean updating_ui;

  /* Canvas transform & drag state */
  double canvas_scale;
  double canvas_offset_x;
  double canvas_offset_y;
  int canvas_min_x;
  int canvas_min_y;
  gboolean dragging;
  int drag_index;
  double drag_start_px;
  double drag_start_py;
  int drag_orig_x;
  int drag_orig_y;
} DisplayApp;

/* -------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------- */

static int
mode_refresh_hz (const XRRModeInfo *m)
{
  double vtotal = m->vTotal;
  if (m->modeFlags & RR_DoubleScan)
    vtotal *= 2.0;
  if (m->modeFlags & RR_Interlace)
    vtotal /= 2.0;
  if (m->hTotal == 0 || vtotal <= 0.0)
    return 0;
  return (int) ((double) m->dotClock / ((double) m->hTotal * vtotal) + 0.5);
}

static const XRRModeInfo *
find_mode_info (XRRScreenResources *res, RRMode id)
{
  int i;
  for (i = 0; i < res->nmode; i++)
    if (res->modes[i].id == id)
      return &res->modes[i];
  return NULL;
}

static void
output_effective_size (const OutputItem *o, int *w, int *h)
{
  if (o->rotation & (RR_Rotate_90 | RR_Rotate_270))
    {
      *w = o->height;
      *h = o->width;
    }
  else
    {
      *w = o->width;
      *h = o->height;
    }
}

static const char *
rotation_to_xml (Rotation rot)
{
  switch (rot)
    {
    case RR_Rotate_90:
      return "left";
    case RR_Rotate_180:
      return "upside_down";
    case RR_Rotate_270:
      return "right";
    default:
      return "normal";
    }
}

static const char *
rotation_to_label (Rotation rot)
{
  switch (rot)
    {
    case RR_Rotate_90:
      return _("Counterclockwise");
    case RR_Rotate_180:
      return _("180 Degrees");
    case RR_Rotate_270:
      return _("Clockwise");
    default:
      return _("Normal");
    }
}

static int
compare_modes (const void *a, const void *b)
{
  const ModeEntry *ma = a;
  const ModeEntry *mb = b;
  int area_a = ma->width * ma->height;
  int area_b = mb->width * mb->height;

  if (area_b != area_a)
    return area_b - area_a;
  if (mb->width != ma->width)
    return mb->width - ma->width;
  return mb->rate - ma->rate;
}

static RRMode
find_mode_for_output (const OutputItem *o, int width, int height, int rate, int *out_rate)
{
  RRMode best = None;
  int best_diff = G_MAXINT;
  int best_hz = 0;
  int i;

  for (i = 0; i < o->n_modes; i++)
    {
      int diff;
      if (o->modes[i].width != width || o->modes[i].height != height)
        continue;
      diff = (rate > 0) ? ABS (o->modes[i].rate - rate) : -o->modes[i].rate;
      if (best == None || diff < best_diff)
        {
          best = o->modes[i].id;
          best_diff = diff;
          best_hz = o->modes[i].rate;
        }
    }

  if (out_rate)
    *out_rate = best_hz;
  return best;
}

static int
count_enabled_outputs (const DisplayApp *app)
{
  int i, count = 0;
  for (i = 0; i < app->n_outputs; i++)
    if (app->outputs[i].enabled)
      count++;
  return count;
}

static void
normalize_positions (DisplayApp *app)
{
  int i;
  int min_x = G_MAXINT;
  int min_y = G_MAXINT;

  for (i = 0; i < app->n_outputs; i++)
    {
      if (!app->outputs[i].enabled)
        continue;
      if (app->outputs[i].x < min_x)
        min_x = app->outputs[i].x;
      if (app->outputs[i].y < min_y)
        min_y = app->outputs[i].y;
    }

  if (min_x == G_MAXINT)
    return;

  for (i = 0; i < app->n_outputs; i++)
    {
      if (!app->outputs[i].enabled)
        continue;
      app->outputs[i].x -= min_x;
      app->outputs[i].y -= min_y;
    }
}

/* -------------------------------------------------------------------------
 * Query RandR 1.2+ outputs & snapshots
 * ------------------------------------------------------------------------- */

static void
free_outputs (DisplayApp *app)
{
  int i;
  for (i = 0; i < app->n_outputs; i++)
    {
      g_free (app->outputs[i].name);
      g_free (app->outputs[i].possible_crtcs);
      g_free (app->outputs[i].modes);
    }
  g_free (app->outputs);
  app->outputs = NULL;
  app->n_outputs = 0;
}

static XRRScreenResources *
get_screen_resources (DisplayApp *app, gboolean force_probe)
{
  if (!force_probe && (app->rr_major > 1 || app->rr_minor >= 3))
    return XRRGetScreenResourcesCurrent (app->xdisplay, app->xroot);
  return XRRGetScreenResources (app->xdisplay, app->xroot);
}

static void
read_randr_outputs (DisplayApp *app, gboolean force_probe)
{
  XRRScreenResources *res;
  RROutput primary_output = None;
  GArray *list;
  int i;
  char *prev_selected_name = NULL;

  if (app->selected >= 0 && app->selected < app->n_outputs)
    prev_selected_name = g_strdup (app->outputs[app->selected].name);

  free_outputs (app);

  XRRGetScreenSizeRange (app->xdisplay, app->xroot,
                         &app->min_screen_w, &app->min_screen_h,
                         &app->max_screen_w, &app->max_screen_h);

  res = get_screen_resources (app, force_probe);
  if (!res)
    {
      g_free (prev_selected_name);
      return;
    }

  if (app->rr_major > 1 || app->rr_minor >= 3)
    primary_output = XRRGetOutputPrimary (app->xdisplay, app->xroot);

  list = g_array_new (FALSE, TRUE, sizeof (OutputItem));

  for (i = 0; i < res->noutput; i++)
    {
      XRROutputInfo *oi = XRRGetOutputInfo (app->xdisplay, res, res->outputs[i]);
      OutputItem item;
      int j;
      GArray *modes;

      if (!oi)
        continue;

      if (oi->connection != RR_Connected || oi->nmode == 0)
        {
          XRRFreeOutputInfo (oi);
          continue;
        }

      memset (&item, 0, sizeof (item));
      item.id = res->outputs[i];
      item.name = g_strdup (oi->name);
      item.current_crtc = oi->crtc;
      item.rotation = RR_Rotate_0;
      item.supported_rotations = RR_Rotate_0;
      item.primary = (primary_output != None && item.id == primary_output);

      if (oi->ncrtc > 0)
        {
          item.n_crtcs = oi->ncrtc;
          item.possible_crtcs = g_new (RRCrtc, oi->ncrtc);
          for (j = 0; j < oi->ncrtc; j++)
            {
              XRRCrtcInfo *ci;
              item.possible_crtcs[j] = oi->crtcs[j];
              ci = XRRGetCrtcInfo (app->xdisplay, res, oi->crtcs[j]);
              if (ci)
                {
                  item.supported_rotations |= (ci->rotations & (RR_Rotate_0 | RR_Rotate_90 | RR_Rotate_180 | RR_Rotate_270));
                  XRRFreeCrtcInfo (ci);
                }
            }
        }

      modes = g_array_new (FALSE, FALSE, sizeof (ModeEntry));
      for (j = 0; j < oi->nmode; j++)
        {
          const XRRModeInfo *mi = find_mode_info (res, oi->modes[j]);
          ModeEntry me;
          if (!mi || mi->width == 0 || mi->height == 0)
            continue;
          me.id = mi->id;
          me.width = (int) mi->width;
          me.height = (int) mi->height;
          me.rate = mode_refresh_hz (mi);
          g_array_append_val (modes, me);
        }

      if (modes->len > 1)
        qsort (modes->data, modes->len, sizeof (ModeEntry), compare_modes);

      item.n_modes = (int) modes->len;
      item.modes = (ModeEntry *) g_array_free (modes, FALSE);

      if (oi->crtc != None)
        {
          XRRCrtcInfo *ci = XRRGetCrtcInfo (app->xdisplay, res, oi->crtc);
          if (ci && ci->mode != None)
            {
              const XRRModeInfo *cur_m = find_mode_info (res, ci->mode);
              item.enabled = TRUE;
              item.x = ci->x;
              item.y = ci->y;
              item.mode = ci->mode;
              item.rotation = ci->rotation & (RR_Rotate_0 | RR_Rotate_90 | RR_Rotate_180 | RR_Rotate_270);
              if (item.rotation == 0)
                item.rotation = RR_Rotate_0;
              if (cur_m)
                {
                  item.width = (int) cur_m->width;
                  item.height = (int) cur_m->height;
                  item.rate = mode_refresh_hz (cur_m);
                }
            }
          if (ci)
            XRRFreeCrtcInfo (ci);
        }

      /* If disabled, prefill its preferred/first mode for when the user enables it. */
      if (!item.enabled && item.n_modes > 0)
        {
          const XRRModeInfo *pref = find_mode_info (res, oi->modes[0]);
          if (pref)
            {
              item.mode = pref->id;
              item.width = (int) pref->width;
              item.height = (int) pref->height;
              item.rate = mode_refresh_hz (pref);
            }
          else
            {
              item.mode = item.modes[0].id;
              item.width = item.modes[0].width;
              item.height = item.modes[0].height;
              item.rate = item.modes[0].rate;
            }
        }

      g_array_append_val (list, item);
      XRRFreeOutputInfo (oi);
    }

  app->n_outputs = (int) list->len;
  app->outputs = (OutputItem *) g_array_free (list, FALSE);
  XRRFreeScreenResources (res);

  /* Ensure one enabled output is always marked primary if XRandR had none set. */
  {
    gboolean have_primary = FALSE;
    int origin_idx = -1;
    int first_enabled = -1;
    for (i = 0; i < app->n_outputs; i++)
      {
        if (!app->outputs[i].enabled)
          continue;
        if (first_enabled < 0)
          first_enabled = i;
        if (app->outputs[i].x == 0 && app->outputs[i].y == 0 && origin_idx < 0)
          origin_idx = i;
        if (app->outputs[i].primary)
          have_primary = TRUE;
      }
    if (!have_primary)
      {
        int def = (origin_idx >= 0) ? origin_idx : first_enabled;
        if (def >= 0)
          app->outputs[def].primary = TRUE;
      }
  }

  /* Detect clone mode (2+ enabled outputs at identical origin). */
  app->clone = FALSE;
  if (count_enabled_outputs (app) >= 2)
    {
      gboolean all_same_origin = TRUE;
      int first_x = 0, first_y = 0;
      gboolean have_first = FALSE;
      for (i = 0; i < app->n_outputs; i++)
        {
          if (!app->outputs[i].enabled)
            continue;
          if (!have_first)
            {
              first_x = app->outputs[i].x;
              first_y = app->outputs[i].y;
              have_first = TRUE;
            }
          else if (app->outputs[i].x != first_x || app->outputs[i].y != first_y)
            {
              all_same_origin = FALSE;
              break;
            }
        }
      app->clone = all_same_origin;
    }

  /* Restore selection by name, or pick primary / first enabled output. */
  app->selected = 0;
  if (prev_selected_name)
    {
      for (i = 0; i < app->n_outputs; i++)
        if (g_strcmp0 (app->outputs[i].name, prev_selected_name) == 0)
          {
            app->selected = i;
            break;
          }
      g_free (prev_selected_name);
    }
  else
    {
      for (i = 0; i < app->n_outputs; i++)
        if (app->outputs[i].primary)
          {
            app->selected = i;
            break;
          }
    }
}

static RandrSnapshot *
take_randr_snapshot (DisplayApp *app)
{
  XRRScreenResources *res = get_screen_resources (app, FALSE);
  RandrSnapshot *snap;
  int screen_num;
  int i;

  if (!res)
    return NULL;

  screen_num = gdk_screen_get_number (app->screen);
  snap = g_new0 (RandrSnapshot, 1);
  snap->screen_width = DisplayWidth (app->xdisplay, screen_num);
  snap->screen_height = DisplayHeight (app->xdisplay, screen_num);
  snap->screen_mm_width = DisplayWidthMM (app->xdisplay, screen_num);
  snap->screen_mm_height = DisplayHeightMM (app->xdisplay, screen_num);
  if (app->rr_major > 1 || app->rr_minor >= 3)
    snap->primary = XRRGetOutputPrimary (app->xdisplay, app->xroot);

  snap->n_crtcs = res->ncrtc;
  snap->crtcs = g_new0 (CrtcSnapshot, res->ncrtc);

  for (i = 0; i < res->ncrtc; i++)
    {
      XRRCrtcInfo *ci = XRRGetCrtcInfo (app->xdisplay, res, res->crtcs[i]);
      snap->crtcs[i].id = res->crtcs[i];
      if (ci)
        {
          snap->crtcs[i].mode = ci->mode;
          snap->crtcs[i].x = ci->x;
          snap->crtcs[i].y = ci->y;
          snap->crtcs[i].rotation = ci->rotation;
          snap->crtcs[i].n_outputs = ci->noutput;
          if (ci->noutput > 0)
            {
              snap->crtcs[i].outputs = g_memdup2 (ci->outputs, sizeof (RROutput) * (gsize) ci->noutput);
            }
          XRRFreeCrtcInfo (ci);
        }
    }

  XRRFreeScreenResources (res);
  return snap;
}

static void
free_randr_snapshot (RandrSnapshot *snap)
{
  int i;
  if (!snap)
    return;
  for (i = 0; i < snap->n_crtcs; i++)
    g_free (snap->crtcs[i].outputs);
  g_free (snap->crtcs);
  g_free (snap);
}

static void
restore_randr_snapshot (DisplayApp *app, const RandrSnapshot *snap)
{
  XRRScreenResources *res;
  int i;

  if (!snap)
    return;

  res = get_screen_resources (app, FALSE);
  if (!res)
    return;

  gdk_error_trap_push ();
  XGrabServer (app->xdisplay);

  for (i = 0; i < res->ncrtc; i++)
    {
      XRRSetCrtcConfig (app->xdisplay, res, res->crtcs[i], CurrentTime,
                        0, 0, None, RR_Rotate_0, NULL, 0);
    }

  XRRSetScreenSize (app->xdisplay, app->xroot,
                    snap->screen_width, snap->screen_height,
                    MAX (1, snap->screen_mm_width),
                    MAX (1, snap->screen_mm_height));

  for (i = 0; i < snap->n_crtcs; i++)
    {
      if (snap->crtcs[i].mode != None && snap->crtcs[i].n_outputs > 0)
        {
          XRRSetCrtcConfig (app->xdisplay, res, snap->crtcs[i].id, CurrentTime,
                            snap->crtcs[i].x, snap->crtcs[i].y,
                            snap->crtcs[i].mode, snap->crtcs[i].rotation,
                            snap->crtcs[i].outputs, snap->crtcs[i].n_outputs);
        }
    }

  if (app->rr_major > 1 || app->rr_minor >= 3)
    XRRSetOutputPrimary (app->xdisplay, app->xroot, snap->primary);

  XUngrabServer (app->xdisplay);
  XSync (app->xdisplay, False);
  gdk_error_trap_pop ();

  XRRFreeScreenResources (res);
}

/* -------------------------------------------------------------------------
 * Apply XRandR 1.2+ configuration
 * ------------------------------------------------------------------------- */

static gboolean
assign_crtcs_rec (DisplayApp *app, int idx, GArray *used_crtcs)
{
  int i;
  guint j;
  OutputItem *o;

  if (idx >= app->n_outputs)
    return TRUE;

  o = &app->outputs[idx];
  if (!o->enabled || o->mode == None)
    {
      o->assigned_crtc = None;
      return assign_crtcs_rec (app, idx + 1, used_crtcs);
    }

  /* Try current_crtc first, then remaining possible CRTCs. */
  for (i = -1; i < o->n_crtcs; i++)
    {
      RRCrtc cand;
      gboolean taken = FALSE;

      if (i == -1)
        {
          if (o->current_crtc == None)
            continue;
          cand = o->current_crtc;
        }
      else
        {
          cand = o->possible_crtcs[i];
          if (cand == o->current_crtc)
            continue;
        }

      for (j = 0; j < used_crtcs->len; j++)
        {
          if (g_array_index (used_crtcs, RRCrtc, j) == cand)
            {
              taken = TRUE;
              break;
            }
        }
      if (taken)
        continue;

      o->assigned_crtc = cand;
      g_array_append_val (used_crtcs, cand);
      if (assign_crtcs_rec (app, idx + 1, used_crtcs))
        return TRUE;
      g_array_remove_index (used_crtcs, used_crtcs->len - 1);
      o->assigned_crtc = None;
    }

  return FALSE;
}

static gboolean
apply_randr_configuration (DisplayApp *app, char **error_out)
{
  XRRScreenResources *res;
  GArray *used_crtcs;
  int total_w = 0, total_h = 0;
  int mm_w, mm_h;
  RROutput primary_out = None;
  int i;

  if (count_enabled_outputs (app) == 0)
    {
      if (error_out)
        *error_out = g_strdup (_("At least one display must remain enabled."));
      return FALSE;
    }

  normalize_positions (app);

  for (i = 0; i < app->n_outputs; i++)
    {
      OutputItem *o = &app->outputs[i];
      int eff_w, eff_h;
      if (!o->enabled)
        continue;
      if (o->mode == None)
        o->mode = find_mode_for_output (o, o->width, o->height, o->rate, &o->rate);
      if (o->mode == None)
        {
          if (error_out)
            *error_out = g_strdup_printf (_("No valid mode found for %s."), o->name);
          return FALSE;
        }
      output_effective_size (o, &eff_w, &eff_h);
      if (o->x + eff_w > total_w)
        total_w = o->x + eff_w;
      if (o->y + eff_h > total_h)
        total_h = o->y + eff_h;
      if (o->primary)
        primary_out = o->id;
    }

  if (primary_out == None)
    {
      for (i = 0; i < app->n_outputs; i++)
        {
          if (app->outputs[i].enabled)
            {
              app->outputs[i].primary = TRUE;
              primary_out = app->outputs[i].id;
              break;
            }
        }
    }

  if (total_w < app->min_screen_w)
    total_w = app->min_screen_w;
  if (total_h < app->min_screen_h)
    total_h = app->min_screen_h;

  if (total_w > app->max_screen_w || total_h > app->max_screen_h)
    {
      if (error_out)
        *error_out = g_strdup_printf (
          _("The requested virtual size (%dx%d) exceeds the maximum supported by the graphics driver (%dx%d)."),
          total_w, total_h, app->max_screen_w, app->max_screen_h);
      return FALSE;
    }

  used_crtcs = g_array_new (FALSE, FALSE, sizeof (RRCrtc));
  if (!assign_crtcs_rec (app, 0, used_crtcs))
    {
      g_array_free (used_crtcs, TRUE);
      if (error_out)
        *error_out = g_strdup (_("Not enough available CRTCs to drive all enabled displays simultaneously."));
      return FALSE;
    }
  g_array_free (used_crtcs, TRUE);

  res = get_screen_resources (app, FALSE);
  if (!res)
    {
      if (error_out)
        *error_out = g_strdup (_("Could not query XRandR screen resources."));
      return FALSE;
    }

  mm_w = (int) ((25.4 * total_w) / 96.0 + 0.5);
  mm_h = (int) ((25.4 * total_h) / 96.0 + 0.5);

  gdk_error_trap_push ();
  XGrabServer (app->xdisplay);

  for (i = 0; i < res->ncrtc; i++)
    {
      XRRSetCrtcConfig (app->xdisplay, res, res->crtcs[i], CurrentTime,
                        0, 0, None, RR_Rotate_0, NULL, 0);
    }

  XRRSetScreenSize (app->xdisplay, app->xroot, total_w, total_h, mm_w, mm_h);

  for (i = 0; i < app->n_outputs; i++)
    {
      OutputItem *o = &app->outputs[i];
      if (o->enabled && o->assigned_crtc != None)
        {
          XRRSetCrtcConfig (app->xdisplay, res, o->assigned_crtc, CurrentTime,
                            o->x, o->y, o->mode, o->rotation, &o->id, 1);
          o->current_crtc = o->assigned_crtc;
        }
      else
        {
          o->current_crtc = None;
        }
    }

  if (app->rr_major > 1 || app->rr_minor >= 3)
    XRRSetOutputPrimary (app->xdisplay, app->xroot, primary_out);

  XUngrabServer (app->xdisplay);
  XSync (app->xdisplay, False);

  if (gdk_error_trap_pop () != 0)
    {
      XRRFreeScreenResources (res);
      if (error_out)
        *error_out = g_strdup (_("The X Server rejected the requested display configuration."));
      return FALSE;
    }

  XRRFreeScreenResources (res);
  return TRUE;
}

/* -------------------------------------------------------------------------
 * Persistence to $XDG_CONFIG_HOME/monitors.xml (preserves other configs)
 * ------------------------------------------------------------------------- */

typedef struct {
  char *name;
  gboolean enabled;
  int width;
  int height;
  int rate;
  int x;
  int y;
  char *rotation;
  gboolean primary;
} XmlOutput;

typedef struct {
  gboolean clone;
  GPtrArray *outputs; /* XmlOutput* */
} XmlConfig;

static void
xml_output_free (XmlOutput *o)
{
  if (!o)
    return;
  g_free (o->name);
  g_free (o->rotation);
  g_free (o);
}

static void
xml_config_free (XmlConfig *c)
{
  guint i;
  if (!c)
    return;
  if (c->outputs)
    {
      for (i = 0; i < c->outputs->len; i++)
        xml_output_free (g_ptr_array_index (c->outputs, i));
      g_ptr_array_free (c->outputs, TRUE);
    }
  g_free (c);
}

typedef struct {
  GPtrArray *configs;
  XmlConfig *cur_cfg;
  XmlOutput *cur_out;
  char *cur_elem;
} XmlParseState;

static void
xml_start_el (GMarkupParseContext *ctx,
              const gchar         *name,
              const gchar        **attr_names,
              const gchar        **attr_vals,
              gpointer             user_data,
              GError             **error)
{
  XmlParseState *s = user_data;
  g_free (s->cur_elem);
  s->cur_elem = g_strdup (name);

  if (strcmp (name, "configuration") == 0)
    {
      s->cur_cfg = g_new0 (XmlConfig, 1);
      s->cur_cfg->outputs = g_ptr_array_new ();
    }
  else if (strcmp (name, "output") == 0 && s->cur_cfg)
    {
      int i;
      s->cur_out = g_new0 (XmlOutput, 1);
      s->cur_out->rotation = g_strdup ("normal");
      for (i = 0; attr_names[i] != NULL; i++)
        {
          if (strcmp (attr_names[i], "name") == 0)
            {
              g_free (s->cur_out->name);
              s->cur_out->name = g_strdup (attr_vals[i]);
            }
        }
    }
}

static void
xml_end_el (GMarkupParseContext *ctx,
            const gchar         *name,
            gpointer             user_data,
            GError             **error)
{
  XmlParseState *s = user_data;

  if (strcmp (name, "output") == 0 && s->cur_out)
    {
      if (s->cur_cfg && s->cur_out->name)
        g_ptr_array_add (s->cur_cfg->outputs, s->cur_out);
      else
        xml_output_free (s->cur_out);
      s->cur_out = NULL;
    }
  else if (strcmp (name, "configuration") == 0 && s->cur_cfg)
    {
      g_ptr_array_add (s->configs, s->cur_cfg);
      s->cur_cfg = NULL;
    }

  g_free (s->cur_elem);
  s->cur_elem = NULL;
}

static void
xml_text_cb (GMarkupParseContext *ctx,
             const gchar         *text,
             gsize                text_len,
             gpointer             user_data,
             GError             **error)
{
  XmlParseState *s = user_data;
  char *val;

  if (!s->cur_elem)
    return;
  val = g_strstrip (g_strndup (text, text_len));
  if (val[0] == '\0')
    {
      g_free (val);
      return;
    }

  if (s->cur_out)
    {
      if (strcmp (s->cur_elem, "width") == 0)
        {
          s->cur_out->width = atoi (val);
          if (s->cur_out->width > 0)
            s->cur_out->enabled = TRUE;
        }
      else if (strcmp (s->cur_elem, "height") == 0)
        {
          s->cur_out->height = atoi (val);
          if (s->cur_out->height > 0)
            s->cur_out->enabled = TRUE;
        }
      else if (strcmp (s->cur_elem, "rate") == 0)
        s->cur_out->rate = atoi (val);
      else if (strcmp (s->cur_elem, "x") == 0)
        s->cur_out->x = atoi (val);
      else if (strcmp (s->cur_elem, "y") == 0)
        s->cur_out->y = atoi (val);
      else if (strcmp (s->cur_elem, "rotation") == 0)
        {
          g_free (s->cur_out->rotation);
          s->cur_out->rotation = g_strdup (val);
        }
      else if (strcmp (s->cur_elem, "primary") == 0)
        s->cur_out->primary = (strcmp (val, "yes") == 0 || strcmp (val, "true") == 0);
    }
  else if (s->cur_cfg && strcmp (s->cur_elem, "clone") == 0)
    {
      s->cur_cfg->clone = (strcmp (val, "yes") == 0 || strcmp (val, "true") == 0);
    }

  g_free (val);
}

static gboolean
xml_config_matches_app (const XmlConfig *cfg, const DisplayApp *app)
{
  int i;
  if ((int) cfg->outputs->len != app->n_outputs)
    return FALSE;

  for (i = 0; i < app->n_outputs; i++)
    {
      guint j;
      gboolean found = FALSE;
      for (j = 0; j < cfg->outputs->len; j++)
        {
          XmlOutput *xo = g_ptr_array_index (cfg->outputs, j);
          if (g_strcmp0 (xo->name, app->outputs[i].name) == 0)
            {
              found = TRUE;
              break;
            }
        }
      if (!found)
        return FALSE;
    }

  return TRUE;
}

static void
save_monitors_xml (const DisplayApp *app)
{
  char *dir = g_strdup (g_get_user_config_dir ());
  char *path = g_build_filename (dir, "monitors.xml", NULL);
  char *existing = NULL;
  gsize len = 0;
  XmlParseState state = { 0 };
  GString *out;
  guint ci, oi;
  int i;

  state.configs = g_ptr_array_new ();

  if (g_file_get_contents (path, &existing, &len, NULL))
    {
      GMarkupParser mp = { xml_start_el, xml_end_el, xml_text_cb, NULL, NULL };
      GMarkupParseContext *ctx = g_markup_parse_context_new (&mp, 0, &state, NULL);
      g_markup_parse_context_parse (ctx, existing, (gssize) len, NULL);
      g_markup_parse_context_end_parse (ctx, NULL);
      g_markup_parse_context_free (ctx);
      g_free (existing);
      g_free (state.cur_elem);
      xml_output_free (state.cur_out);
      xml_config_free (state.cur_cfg);
    }

  out = g_string_new ("<monitors version=\"1\">\n");

  for (ci = 0; ci < state.configs->len; ci++)
    {
      XmlConfig *cfg = g_ptr_array_index (state.configs, ci);
      if (xml_config_matches_app (cfg, app))
        continue;

      g_string_append (out, "  <configuration>\n");
      g_string_append_printf (out, "    <clone>%s</clone>\n", cfg->clone ? "yes" : "no");
      for (oi = 0; oi < cfg->outputs->len; oi++)
        {
          XmlOutput *xo = g_ptr_array_index (cfg->outputs, oi);
          char *esc_name = g_markup_escape_text (xo->name, -1);
          g_string_append_printf (out, "    <output name=\"%s\">\n", esc_name);
          g_free (esc_name);
          if (xo->enabled)
            {
              char *esc_rot = g_markup_escape_text (xo->rotation ? xo->rotation : "normal", -1);
              g_string_append_printf (out, "      <width>%d</width>\n", xo->width);
              g_string_append_printf (out, "      <height>%d</height>\n", xo->height);
              g_string_append_printf (out, "      <rate>%d</rate>\n", xo->rate);
              g_string_append_printf (out, "      <x>%d</x>\n", xo->x);
              g_string_append_printf (out, "      <y>%d</y>\n", xo->y);
              g_string_append_printf (out, "      <rotation>%s</rotation>\n", esc_rot);
              g_string_append_printf (out, "      <primary>%s</primary>\n", xo->primary ? "yes" : "no");
              g_free (esc_rot);
            }
          g_string_append (out, "    </output>\n");
        }
      g_string_append (out, "  </configuration>\n");
    }

  /* Append the current configuration */
  g_string_append (out, "  <configuration>\n");
  g_string_append_printf (out, "    <clone>%s</clone>\n", app->clone ? "yes" : "no");
  for (i = 0; i < app->n_outputs; i++)
    {
      const OutputItem *o = &app->outputs[i];
      char *esc_name = g_markup_escape_text (o->name, -1);
      g_string_append_printf (out, "    <output name=\"%s\">\n", esc_name);
      g_free (esc_name);
      if (o->enabled)
        {
          g_string_append_printf (out, "      <width>%d</width>\n", o->width);
          g_string_append_printf (out, "      <height>%d</height>\n", o->height);
          g_string_append_printf (out, "      <rate>%d</rate>\n", o->rate);
          g_string_append_printf (out, "      <x>%d</x>\n", o->x);
          g_string_append_printf (out, "      <y>%d</y>\n", o->y);
          g_string_append_printf (out, "      <rotation>%s</rotation>\n", rotation_to_xml (o->rotation));
          g_string_append_printf (out, "      <primary>%s</primary>\n", o->primary ? "yes" : "no");
        }
      g_string_append (out, "    </output>\n");
    }
  g_string_append (out, "  </configuration>\n");
  g_string_append (out, "</monitors>\n");

  g_mkdir_with_parents (dir, 0700);
  g_file_set_contents (path, out->str, (gssize) out->len, NULL);

  g_string_free (out, TRUE);
  for (ci = 0; ci < state.configs->len; ci++)
    xml_config_free (g_ptr_array_index (state.configs, ci));
  g_ptr_array_free (state.configs, TRUE);
  g_free (path);
  g_free (dir);
}

/* -------------------------------------------------------------------------
 * Interactive Monitor Layout Canvas (Cairo)
 * ------------------------------------------------------------------------- */

static const double monitor_palette[][3] = {
  { 0.45, 0.62, 0.81 }, /* Tango sky blue */
  { 0.54, 0.75, 0.44 }, /* Tango chameleon */
  { 0.88, 0.66, 0.36 }, /* Tango orange */
  { 0.68, 0.50, 0.66 }, /* Tango plum */
  { 0.80, 0.45, 0.45 }, /* Soft red */
  { 0.45, 0.72, 0.72 }  /* Teal */
};

static void
layout_disabled_outputs_for_preview (DisplayApp *app, int *preview_x, int *preview_y)
{
  int max_x = 0;
  int i;

  for (i = 0; i < app->n_outputs; i++)
    {
      int w, h;
      if (!app->outputs[i].enabled)
        continue;
      output_effective_size (&app->outputs[i], &w, &h);
      preview_x[i] = app->outputs[i].x;
      preview_y[i] = app->outputs[i].y;
      if (preview_x[i] + w > max_x)
        max_x = preview_x[i] + w;
    }

  for (i = 0; i < app->n_outputs; i++)
    {
      int w, h;
      if (app->outputs[i].enabled)
        continue;
      output_effective_size (&app->outputs[i], &w, &h);
      preview_x[i] = max_x + 120;
      preview_y[i] = 0;
      max_x = preview_x[i] + w;
    }
}

static gboolean
canvas_expose_cb (GtkWidget *widget, GdkEventExpose *event, DisplayApp *app)
{
  cairo_t *cr;
  int alloc_w = widget->allocation.width;
  int alloc_h = widget->allocation.height;
  int *px, *py;
  int min_x = G_MAXINT, min_y = G_MAXINT;
  int max_x = G_MININT, max_y = G_MININT;
  int span_w, span_h;
  double pad = 20.0;
  double scale;
  int i;

  cr = gdk_cairo_create (widget->window);
  gdk_cairo_rectangle (cr, &event->area);
  cairo_clip (cr);

  /* Backdrop */
  cairo_set_source_rgb (cr, 0.90, 0.90, 0.89);
  cairo_paint (cr);

  /* Border */
  cairo_set_source_rgb (cr, 0.55, 0.55, 0.55);
  cairo_set_line_width (cr, 1.0);
  cairo_rectangle (cr, 0.5, 0.5, alloc_w - 1.0, alloc_h - 1.0);
  cairo_stroke (cr);

  if (app->n_outputs == 0)
    {
      cairo_destroy (cr);
      return FALSE;
    }

  px = g_new0 (int, app->n_outputs);
  py = g_new0 (int, app->n_outputs);
  layout_disabled_outputs_for_preview (app, px, py);

  for (i = 0; i < app->n_outputs; i++)
    {
      int w, h;
      output_effective_size (&app->outputs[i], &w, &h);
      if (w <= 0) w = 800;
      if (h <= 0) h = 600;
      if (px[i] < min_x) min_x = px[i];
      if (py[i] < min_y) min_y = py[i];
      if (px[i] + w > max_x) max_x = px[i] + w;
      if (py[i] + h > max_y) max_y = py[i] + h;
    }

  span_w = MAX (1, max_x - min_x);
  span_h = MAX (1, max_y - min_y);

  scale = MIN ((alloc_w - 2 * pad) / (double) span_w,
               (alloc_h - 2 * pad) / (double) span_h);
  if (scale > 0.14)
    scale = 0.14;

  app->canvas_scale = scale;
  app->canvas_min_x = min_x;
  app->canvas_min_y = min_y;
  app->canvas_offset_x = (alloc_w - span_w * scale) / 2.0;
  app->canvas_offset_y = (alloc_h - span_h * scale) / 2.0;

  /* Draw non-selected outputs first, selected output on top */
  for (int pass = 0; pass < 2; pass++)
    {
      for (i = 0; i < app->n_outputs; i++)
        {
          OutputItem *o = &app->outputs[i];
          int w, h;
          double rx, ry, rw, rh;
          const double *col;
          cairo_text_extents_t ext;
          char *sub;

          if ((pass == 0 && i == app->selected) ||
              (pass == 1 && i != app->selected))
            continue;

          output_effective_size (o, &w, &h);
          if (w <= 0) w = 800;
          if (h <= 0) h = 600;

          rx = app->canvas_offset_x + (px[i] - min_x) * scale;
          ry = app->canvas_offset_y + (py[i] - min_y) * scale;
          rw = MAX (44.0, w * scale);
          rh = MAX (32.0, h * scale);

          o->canvas_rect.x = (int) rx;
          o->canvas_rect.y = (int) ry;
          o->canvas_rect.width = (int) rw;
          o->canvas_rect.height = (int) rh;

          if (o->enabled)
            {
              col = monitor_palette[i % (int) G_N_ELEMENTS (monitor_palette)];
              cairo_set_source_rgb (cr, col[0], col[1], col[2]);
            }
          else
            {
              cairo_set_source_rgb (cr, 0.72, 0.72, 0.72);
            }

          cairo_rectangle (cr, rx, ry, rw, rh);
          cairo_fill (cr);

          /* Subtle top panel strip on primary monitor */
          if (o->enabled && o->primary)
            {
              cairo_set_source_rgba (cr, 0.12, 0.12, 0.12, 0.55);
              cairo_rectangle (cr, rx + 1.0, ry + 1.0, rw - 2.0, MIN (10.0, rh * 0.14));
              cairo_fill (cr);
            }

          /* Frame border */
          if (i == app->selected)
            {
              cairo_set_source_rgb (cr, 0.10, 0.10, 0.10);
              cairo_set_line_width (cr, 3.0);
            }
          else
            {
              cairo_set_source_rgb (cr, 0.25, 0.25, 0.25);
              cairo_set_line_width (cr, 1.2);
            }
          cairo_rectangle (cr, rx + 0.5, ry + 0.5, rw - 1.0, rh - 1.0);
          cairo_stroke (cr);

          /* Output label */
          cairo_select_font_face (cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
          cairo_set_font_size (cr, 12.0);
          cairo_set_source_rgb (cr, 0.08, 0.08, 0.08);
          cairo_text_extents (cr, o->name, &ext);
          cairo_move_to (cr, rx + (rw - ext.width) / 2.0, ry + rh / 2.0 - 2.0);
          cairo_show_text (cr, o->name);

          /* Resolution / Off subtitle */
          cairo_select_font_face (cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
          cairo_set_font_size (cr, 10.0);
          if (o->enabled)
            sub = g_strdup_printf ("%dx%d%s", w, h, o->primary ? " *" : "");
          else
            sub = g_strdup (_("(Off)"));
          cairo_text_extents (cr, sub, &ext);
          cairo_move_to (cr, rx + (rw - ext.width) / 2.0, ry + rh / 2.0 + 13.0);
          cairo_show_text (cr, sub);
          g_free (sub);
        }
    }

  g_free (px);
  g_free (py);
  cairo_destroy (cr);
  return FALSE;
}

static void update_output_controls (DisplayApp *app);

static gboolean
canvas_button_press_cb (GtkWidget *widget, GdkEventButton *event, DisplayApp *app)
{
  int i;
  int hit = -1;

  if (event->button != 1)
    return FALSE;

  /* Check selected monitor first (drawn on top), then others */
  if (app->selected >= 0 && app->selected < app->n_outputs)
    {
      GdkRectangle *r = &app->outputs[app->selected].canvas_rect;
      if (event->x >= r->x && event->x <= r->x + r->width &&
          event->y >= r->y && event->y <= r->y + r->height)
        hit = app->selected;
    }

  if (hit < 0)
    {
      for (i = 0; i < app->n_outputs; i++)
        {
          GdkRectangle *r = &app->outputs[i].canvas_rect;
          if (event->x >= r->x && event->x <= r->x + r->width &&
              event->y >= r->y && event->y <= r->y + r->height)
            {
              hit = i;
              break;
            }
        }
    }

  if (hit >= 0)
    {
      app->selected = hit;
      update_output_controls (app);
      gtk_widget_queue_draw (app->canvas);

      if (!app->clone && app->outputs[hit].enabled && count_enabled_outputs (app) > 1)
        {
          app->dragging = TRUE;
          app->drag_index = hit;
          app->drag_start_px = event->x;
          app->drag_start_py = event->y;
          app->drag_orig_x = app->outputs[hit].x;
          app->drag_orig_y = app->outputs[hit].y;
        }
    }

  return TRUE;
}

static gboolean
canvas_motion_cb (GtkWidget *widget, GdkEventMotion *event, DisplayApp *app)
{
  OutputItem *o;
  int new_x, new_y;
  int ow, oh;
  int snap_dist;
  int i;

  if (!app->dragging || app->drag_index < 0 || app->drag_index >= app->n_outputs)
    return FALSE;

  if (app->canvas_scale <= 0.0)
    return FALSE;

  o = &app->outputs[app->drag_index];
  output_effective_size (o, &ow, &oh);

  new_x = app->drag_orig_x + (int) ((event->x - app->drag_start_px) / app->canvas_scale);
  new_y = app->drag_orig_y + (int) ((event->y - app->drag_start_py) / app->canvas_scale);

  snap_dist = (int) (14.0 / app->canvas_scale);

  /* Magnetic edge snapping against other enabled monitors */
  for (i = 0; i < app->n_outputs; i++)
    {
      OutputItem *other = &app->outputs[i];
      int aw, ah;
      if (i == app->drag_index || !other->enabled)
        continue;
      output_effective_size (other, &aw, &ah);

      /* Horizontal edge snaps */
      if (ABS (new_x - (other->x + aw)) < snap_dist)
        new_x = other->x + aw;
      else if (ABS ((new_x + ow) - other->x) < snap_dist)
        new_x = other->x - ow;
      else if (ABS (new_x - other->x) < snap_dist)
        new_x = other->x;
      else if (ABS ((new_x + ow) - (other->x + aw)) < snap_dist)
        new_x = other->x + aw - ow;

      /* Vertical edge snaps */
      if (ABS (new_y - (other->y + ah)) < snap_dist)
        new_y = other->y + ah;
      else if (ABS ((new_y + oh) - other->y) < snap_dist)
        new_y = other->y - oh;
      else if (ABS (new_y - other->y) < snap_dist)
        new_y = other->y;
      else if (ABS ((new_y + oh) - (other->y + ah)) < snap_dist)
        new_y = other->y + ah - oh;
    }

  o->x = new_x;
  o->y = new_y;
  gtk_widget_queue_draw (app->canvas);
  return TRUE;
}

static gboolean
canvas_button_release_cb (GtkWidget *widget, GdkEventButton *event, DisplayApp *app)
{
  if (app->dragging)
    {
      app->dragging = FALSE;
      app->drag_index = -1;
      normalize_positions (app);
      gtk_widget_queue_draw (app->canvas);
    }
  return TRUE;
}

/* -------------------------------------------------------------------------
 * UI Population & Callbacks
 * ------------------------------------------------------------------------- */

static void
clear_combo (GtkComboBox *combo)
{
  GtkTreeModel *model = gtk_combo_box_get_model (combo);
  if (GTK_IS_LIST_STORE (model))
    gtk_list_store_clear (GTK_LIST_STORE (model));
}

static void
populate_rate_combo (DisplayApp *app, OutputItem *o)
{
  int i;
  int active = 0;

  clear_combo (GTK_COMBO_BOX (app->rate_combo));
  g_array_set_size (app->rate_values, 0);

  for (i = 0; i < o->n_modes; i++)
    {
      guint k;
      gboolean dup = FALSE;
      char *label;

      if (o->modes[i].width != o->width || o->modes[i].height != o->height)
        continue;

      for (k = 0; k < app->rate_values->len; k++)
        {
          if (g_array_index (app->rate_values, int, k) == o->modes[i].rate)
            {
              dup = TRUE;
              break;
            }
        }
      if (dup)
        continue;

      g_array_append_val (app->rate_values, o->modes[i].rate);
      if (o->modes[i].rate > 0)
        label = g_strdup_printf (_("%d Hz"), o->modes[i].rate);
      else
        label = g_strdup (_("Auto"));
      gtk_combo_box_append_text (GTK_COMBO_BOX (app->rate_combo), label);
      g_free (label);

      if (o->modes[i].rate == o->rate)
        active = (int) app->rate_values->len - 1;
    }

  if (app->rate_values->len > 0)
    gtk_combo_box_set_active (GTK_COMBO_BOX (app->rate_combo), active);
  gtk_widget_set_sensitive (app->rate_combo, o->enabled && app->rate_values->len > 1);
}

static void
update_output_controls (DisplayApp *app)
{
  OutputItem *o;
  char *frame_title;
  int i, active_res = 0, active_rot = 0;
  const Rotation rots[] = { RR_Rotate_0, RR_Rotate_90, RR_Rotate_270, RR_Rotate_180 };

  app->updating_ui = TRUE;

  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (app->clone_check), app->clone);
  gtk_widget_set_sensitive (app->clone_check, app->n_outputs >= 2);

  if (app->n_outputs == 0 || app->selected < 0 || app->selected >= app->n_outputs)
    {
      gtk_widget_set_sensitive (app->output_frame, FALSE);
      app->updating_ui = FALSE;
      return;
    }

  gtk_widget_set_sensitive (app->output_frame, TRUE);
  o = &app->outputs[app->selected];

  frame_title = g_strdup_printf ("<b>%s</b>", o->name);
  gtk_label_set_markup (GTK_LABEL (gtk_frame_get_label_widget (GTK_FRAME (app->output_frame))),
                        frame_title);
  g_free (frame_title);

  /* Enable/disable check (don't allow disabling the last active display) */
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (app->enable_check), o->enabled);
  gtk_widget_set_sensitive (app->enable_check,
                            !o->enabled || count_enabled_outputs (app) > 1);

  /* Resolutions */
  clear_combo (GTK_COMBO_BOX (app->resolution_combo));
  g_array_set_size (app->res_widths, 0);
  g_array_set_size (app->res_heights, 0);

  for (i = 0; i < o->n_modes; i++)
    {
      guint k;
      gboolean dup = FALSE;
      char *label;

      for (k = 0; k < app->res_widths->len; k++)
        {
          if (g_array_index (app->res_widths, int, k) == o->modes[i].width &&
              g_array_index (app->res_heights, int, k) == o->modes[i].height)
            {
              dup = TRUE;
              break;
            }
        }
      if (dup)
        continue;

      g_array_append_val (app->res_widths, o->modes[i].width);
      g_array_append_val (app->res_heights, o->modes[i].height);
      label = g_strdup_printf ("%d x %d", o->modes[i].width, o->modes[i].height);
      gtk_combo_box_append_text (GTK_COMBO_BOX (app->resolution_combo), label);
      g_free (label);

      if (o->modes[i].width == o->width && o->modes[i].height == o->height)
        active_res = (int) app->res_widths->len - 1;
    }

  if (app->res_widths->len > 0)
    gtk_combo_box_set_active (GTK_COMBO_BOX (app->resolution_combo), active_res);
  gtk_widget_set_sensitive (app->resolution_combo, o->enabled && app->res_widths->len > 0);

  /* Refresh rate */
  populate_rate_combo (app, o);

  /* Rotation */
  clear_combo (GTK_COMBO_BOX (app->rotation_combo));
  g_array_set_size (app->rot_values, 0);
  for (i = 0; i < (int) G_N_ELEMENTS (rots); i++)
    {
      Rotation r = rots[i];
      if (!(o->supported_rotations & r) && r != RR_Rotate_0)
        continue;
      g_array_append_val (app->rot_values, r);
      gtk_combo_box_append_text (GTK_COMBO_BOX (app->rotation_combo), rotation_to_label (r));
      if (o->rotation == r)
        active_rot = (int) app->rot_values->len - 1;
    }
  if (app->rot_values->len > 0)
    gtk_combo_box_set_active (GTK_COMBO_BOX (app->rotation_combo), active_rot);
  gtk_widget_set_sensitive (app->rotation_combo, o->enabled && app->rot_values->len > 1);

  /* Primary */
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (app->primary_check), o->primary);
  gtk_widget_set_sensitive (app->primary_check,
                            o->enabled && (app->rr_major > 1 || app->rr_minor >= 3));

  app->updating_ui = FALSE;
}

static void
clone_toggled_cb (GtkToggleButton *button, DisplayApp *app)
{
  int i;
  if (app->updating_ui)
    return;

  app->clone = gtk_toggle_button_get_active (button);

  if (app->clone)
    {
      /* Snap all enabled outputs to (0, 0) and pick highest common resolution if available. */
      int common_w = 0, common_h = 0;
      if (app->n_outputs > 0)
        {
          OutputItem *first = NULL;
          for (i = 0; i < app->n_outputs; i++)
            if (app->outputs[i].enabled)
              {
                first = &app->outputs[i];
                break;
              }
          if (first)
            {
              int m;
              for (m = 0; m < first->n_modes; m++)
                {
                  int mw = first->modes[m].width;
                  int mh = first->modes[m].height;
                  gboolean ok = TRUE;
                  for (i = 0; i < app->n_outputs; i++)
                    {
                      if (!app->outputs[i].enabled)
                        continue;
                      if (find_mode_for_output (&app->outputs[i], mw, mh, 0, NULL) == None)
                        {
                          ok = FALSE;
                          break;
                        }
                    }
                  if (ok)
                    {
                      common_w = mw;
                      common_h = mh;
                      break;
                    }
                }
            }
        }

      for (i = 0; i < app->n_outputs; i++)
        {
          if (!app->outputs[i].enabled)
            continue;
          app->outputs[i].x = 0;
          app->outputs[i].y = 0;
          if (common_w > 0 && common_h > 0)
            {
              app->outputs[i].width = common_w;
              app->outputs[i].height = common_h;
              app->outputs[i].mode = find_mode_for_output (&app->outputs[i],
                                                           common_w, common_h,
                                                           app->outputs[i].rate,
                                                           &app->outputs[i].rate);
            }
        }
    }
  else
    {
      /* Place enabled outputs side-by-side left-to-right. */
      int cur_x = 0;
      for (i = 0; i < app->n_outputs; i++)
        {
          int w, h;
          if (!app->outputs[i].enabled)
            continue;
          output_effective_size (&app->outputs[i], &w, &h);
          app->outputs[i].x = cur_x;
          app->outputs[i].y = 0;
          cur_x += w;
        }
    }

  update_output_controls (app);
  gtk_widget_queue_draw (app->canvas);
}

static void
enable_toggled_cb (GtkToggleButton *button, DisplayApp *app)
{
  OutputItem *o;
  int i;

  if (app->updating_ui || app->selected < 0 || app->selected >= app->n_outputs)
    return;

  o = &app->outputs[app->selected];
  o->enabled = gtk_toggle_button_get_active (button);

  if (o->enabled)
    {
      if (app->clone)
        {
          o->x = 0;
          o->y = 0;
        }
      else
        {
          /* Place to the right of existing enabled monitors. */
          int max_x = 0;
          for (i = 0; i < app->n_outputs; i++)
            {
              int w, h;
              if (i == app->selected || !app->outputs[i].enabled)
                continue;
              output_effective_size (&app->outputs[i], &w, &h);
              if (app->outputs[i].x + w > max_x)
                max_x = app->outputs[i].x + w;
            }
          o->x = max_x;
          o->y = 0;
        }
    }
  else if (o->primary)
    {
      o->primary = FALSE;
      for (i = 0; i < app->n_outputs; i++)
        if (app->outputs[i].enabled)
          {
            app->outputs[i].primary = TRUE;
            break;
          }
    }

  normalize_positions (app);
  update_output_controls (app);
  gtk_widget_queue_draw (app->canvas);
}

static void
resolution_changed_cb (GtkComboBox *combo, DisplayApp *app)
{
  OutputItem *o;
  int idx;

  if (app->updating_ui || app->selected < 0 || app->selected >= app->n_outputs)
    return;

  idx = gtk_combo_box_get_active (combo);
  if (idx < 0 || idx >= (int) app->res_widths->len)
    return;

  o = &app->outputs[app->selected];
  o->width = g_array_index (app->res_widths, int, idx);
  o->height = g_array_index (app->res_heights, int, idx);
  o->mode = find_mode_for_output (o, o->width, o->height, o->rate, &o->rate);

  app->updating_ui = TRUE;
  populate_rate_combo (app, o);
  app->updating_ui = FALSE;
  gtk_widget_queue_draw (app->canvas);
}

static void
rate_changed_cb (GtkComboBox *combo, DisplayApp *app)
{
  OutputItem *o;
  int idx;

  if (app->updating_ui || app->selected < 0 || app->selected >= app->n_outputs)
    return;

  idx = gtk_combo_box_get_active (combo);
  if (idx < 0 || idx >= (int) app->rate_values->len)
    return;

  o = &app->outputs[app->selected];
  o->rate = g_array_index (app->rate_values, int, idx);
  o->mode = find_mode_for_output (o, o->width, o->height, o->rate, &o->rate);
}

static void
rotation_changed_cb (GtkComboBox *combo, DisplayApp *app)
{
  OutputItem *o;
  int idx;

  if (app->updating_ui || app->selected < 0 || app->selected >= app->n_outputs)
    return;

  idx = gtk_combo_box_get_active (combo);
  if (idx < 0 || idx >= (int) app->rot_values->len)
    return;

  o = &app->outputs[app->selected];
  o->rotation = g_array_index (app->rot_values, Rotation, idx);
  gtk_widget_queue_draw (app->canvas);
}

static void
primary_toggled_cb (GtkToggleButton *button, DisplayApp *app)
{
  int i;
  gboolean active;

  if (app->updating_ui || app->selected < 0 || app->selected >= app->n_outputs)
    return;

  active = gtk_toggle_button_get_active (button);
  for (i = 0; i < app->n_outputs; i++)
    app->outputs[i].primary = (i == app->selected) ? active : FALSE;

  gtk_widget_queue_draw (app->canvas);
}

static void
detect_clicked_cb (GtkButton *button, DisplayApp *app)
{
  read_randr_outputs (app, TRUE);
  update_output_controls (app);
  gtk_widget_queue_draw (app->canvas);
}

/* -------------------------------------------------------------------------
 * 20-second Keep / Restore Confirmation Dialog
 * ------------------------------------------------------------------------- */

typedef struct {
  int count;
  GtkWidget *dialog;
} TimeoutData;

static char *
timeout_string (int count)
{
  return g_strdup_printf (
    ngettext ("Testing the new settings. If you don't respond in %d second the previous settings will be restored.",
              "Testing the new settings. If you don't respond in %d seconds the previous settings will be restored.",
              count),
    count);
}

static gboolean
confirm_timeout_cb (gpointer user_data)
{
  TimeoutData *td = user_data;
  char *text;

  td->count--;
  if (td->count <= 0)
    {
      gtk_dialog_response (GTK_DIALOG (td->dialog), GTK_RESPONSE_CANCEL);
      return FALSE;
    }

  text = timeout_string (td->count);
  gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (td->dialog), "%s", text);
  g_free (text);
  return TRUE;
}

static gboolean
confirm_configuration (DisplayApp *app)
{
  GtkWidget *dlg;
  TimeoutData td;
  guint tid;
  int response;
  char *sec;

  dlg = gtk_message_dialog_new (GTK_WINDOW (app->dialog),
                                GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                GTK_MESSAGE_QUESTION,
                                GTK_BUTTONS_NONE,
                                _("Keep This Configuration?"));
  sec = timeout_string (REVERT_COUNT);
  gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dlg), "%s", sec);
  g_free (sec);

  gtk_dialog_add_button (GTK_DIALOG (dlg), _("_Restore Previous Configuration"), GTK_RESPONSE_CANCEL);
  gtk_dialog_add_button (GTK_DIALOG (dlg), _("_Keep This Configuration"), GTK_RESPONSE_ACCEPT);
  gtk_dialog_set_default_response (GTK_DIALOG (dlg), GTK_RESPONSE_CANCEL);

  td.count = REVERT_COUNT;
  td.dialog = dlg;
  tid = g_timeout_add (1000, confirm_timeout_cb, &td);

  response = gtk_dialog_run (GTK_DIALOG (dlg));
  g_source_remove (tid);
  gtk_widget_destroy (dlg);

  return response == GTK_RESPONSE_ACCEPT;
}

static void
dialog_response_cb (GtkDialog *dialog, int response, DisplayApp *app)
{
  if (response == GTK_RESPONSE_APPLY)
    {
      RandrSnapshot *snap;
      char *err_msg = NULL;

      snap = take_randr_snapshot (app);
      if (!apply_randr_configuration (app, &err_msg))
        {
          GtkWidget *err = gtk_message_dialog_new (
            GTK_WINDOW (dialog),
            GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_OK,
            "%s",
            err_msg ? err_msg : _("Could not apply the selected configuration."));
          gtk_dialog_run (GTK_DIALOG (err));
          gtk_widget_destroy (err);
          g_free (err_msg);
          free_randr_snapshot (snap);
          return;
        }

      if (confirm_configuration (app))
        {
          save_monitors_xml (app);
        }
      else
        {
          restore_randr_snapshot (app, snap);
          read_randr_outputs (app, FALSE);
          update_output_controls (app);
          gtk_widget_queue_draw (app->canvas);
        }

      free_randr_snapshot (snap);
    }
  else if (response == GTK_RESPONSE_HELP)
    {
      GError *err = NULL;
      gnome_help_display_desktop_on_screen (NULL, "user-guide", "user-guide.xml",
                                            "goscustdesk-70", app->screen, &err);
      if (err)
        g_error_free (err);
    }
  else
    {
      gtk_main_quit ();
    }
}

/* -------------------------------------------------------------------------
 * Build UI
 * ------------------------------------------------------------------------- */

static GtkWidget *
build_ui (DisplayApp *app)
{
  GtkWidget *dialog;
  GtkWidget *main_vbox;
  GtkWidget *frame;
  GtkWidget *frame_label;
  GtkWidget *table;
  GtkWidget *hbox;
  GtkWidget *detect_btn;
  GtkWidget *lbl;

  dialog = gtk_dialog_new_with_buttons (
    _("Display Preferences"),
    NULL,
    0,
    GTK_STOCK_HELP, GTK_RESPONSE_HELP,
    GTK_STOCK_APPLY, GTK_RESPONSE_APPLY,
    GTK_STOCK_CLOSE, GTK_RESPONSE_CLOSE,
    NULL);
  gtk_dialog_set_has_separator (GTK_DIALOG (dialog), FALSE);
  gtk_container_set_border_width (GTK_CONTAINER (dialog), 6);
  gtk_window_set_resizable (GTK_WINDOW (dialog), TRUE);
  gtk_window_set_default_size (GTK_WINDOW (dialog), 480, -1);
  capplet_set_icon (dialog, "display-capplet.png");

  app->dialog = dialog;

  main_vbox = gtk_vbox_new (FALSE, 10);
  gtk_container_set_border_width (GTK_CONTAINER (main_vbox), 6);
  gtk_box_pack_start (GTK_BOX (GTK_DIALOG (dialog)->vbox), main_vbox, TRUE, TRUE, 0);

  /* Monitor arrangement canvas */
  app->canvas = gtk_drawing_area_new ();
  gtk_widget_set_size_request (app->canvas, 440, 190);
  gtk_widget_add_events (app->canvas,
                         GDK_EXPOSURE_MASK |
                         GDK_BUTTON_PRESS_MASK |
                         GDK_BUTTON_RELEASE_MASK |
                         GDK_POINTER_MOTION_MASK);
  g_signal_connect (app->canvas, "expose-event", G_CALLBACK (canvas_expose_cb), app);
  g_signal_connect (app->canvas, "button-press-event", G_CALLBACK (canvas_button_press_cb), app);
  g_signal_connect (app->canvas, "motion-notify-event", G_CALLBACK (canvas_motion_cb), app);
  g_signal_connect (app->canvas, "button-release-event", G_CALLBACK (canvas_button_release_cb), app);
  gtk_box_pack_start (GTK_BOX (main_vbox), app->canvas, TRUE, TRUE, 0);

  /* Mirror + Detect row */
  hbox = gtk_hbox_new (FALSE, 12);
  gtk_box_pack_start (GTK_BOX (main_vbox), hbox, FALSE, FALSE, 0);

  app->clone_check = gtk_check_button_new_with_mnemonic (_("_Same image in all monitors"));
  g_signal_connect (app->clone_check, "toggled", G_CALLBACK (clone_toggled_cb), app);
  gtk_box_pack_start (GTK_BOX (hbox), app->clone_check, TRUE, TRUE, 0);

  detect_btn = gtk_button_new_with_mnemonic (_("_Detect Monitors"));
  g_signal_connect (detect_btn, "clicked", G_CALLBACK (detect_clicked_cb), app);
  gtk_box_pack_end (GTK_BOX (hbox), detect_btn, FALSE, FALSE, 0);

  /* Per-output settings frame */
  frame = gtk_frame_new (NULL);
  gtk_frame_set_shadow_type (GTK_FRAME (frame), GTK_SHADOW_NONE);
  frame_label = gtk_label_new (NULL);
  gtk_label_set_markup (GTK_LABEL (frame_label), _("<b>Monitor</b>"));
  gtk_frame_set_label_widget (GTK_FRAME (frame), frame_label);
  gtk_box_pack_start (GTK_BOX (main_vbox), frame, FALSE, FALSE, 0);
  app->output_frame = frame;

  table = gtk_table_new (5, 2, FALSE);
  gtk_container_set_border_width (GTK_CONTAINER (table), 8);
  gtk_table_set_row_spacings (GTK_TABLE (table), 6);
  gtk_table_set_col_spacings (GTK_TABLE (table), 12);
  gtk_container_add (GTK_CONTAINER (frame), table);

  /* On / Off */
  app->enable_check = gtk_check_button_new_with_mnemonic (_("_On"));
  g_signal_connect (app->enable_check, "toggled", G_CALLBACK (enable_toggled_cb), app);
  gtk_table_attach (GTK_TABLE (table), app->enable_check, 0, 2, 0, 1,
                    GTK_FILL | GTK_EXPAND, 0, 0, 0);

  /* Resolution */
  lbl = gtk_label_new_with_mnemonic (_("_Resolution:"));
  gtk_misc_set_alignment (GTK_MISC (lbl), 0.0, 0.5);
  gtk_table_attach (GTK_TABLE (table), lbl, 0, 1, 1, 2, GTK_FILL, 0, 0, 0);

  app->resolution_combo = gtk_combo_box_new_text ();
  gtk_label_set_mnemonic_widget (GTK_LABEL (lbl), app->resolution_combo);
  g_signal_connect (app->resolution_combo, "changed", G_CALLBACK (resolution_changed_cb), app);
  gtk_table_attach (GTK_TABLE (table), app->resolution_combo, 1, 2, 1, 2,
                    GTK_FILL | GTK_EXPAND, 0, 0, 0);

  /* Refresh rate */
  lbl = gtk_label_new_with_mnemonic (_("Re_fresh rate:"));
  gtk_misc_set_alignment (GTK_MISC (lbl), 0.0, 0.5);
  gtk_table_attach (GTK_TABLE (table), lbl, 0, 1, 2, 3, GTK_FILL, 0, 0, 0);

  app->rate_combo = gtk_combo_box_new_text ();
  gtk_label_set_mnemonic_widget (GTK_LABEL (lbl), app->rate_combo);
  g_signal_connect (app->rate_combo, "changed", G_CALLBACK (rate_changed_cb), app);
  gtk_table_attach (GTK_TABLE (table), app->rate_combo, 1, 2, 2, 3,
                    GTK_FILL | GTK_EXPAND, 0, 0, 0);

  /* Rotation */
  lbl = gtk_label_new_with_mnemonic (_("R_otation:"));
  gtk_misc_set_alignment (GTK_MISC (lbl), 0.0, 0.5);
  gtk_table_attach (GTK_TABLE (table), lbl, 0, 1, 3, 4, GTK_FILL, 0, 0, 0);

  app->rotation_combo = gtk_combo_box_new_text ();
  gtk_label_set_mnemonic_widget (GTK_LABEL (lbl), app->rotation_combo);
  g_signal_connect (app->rotation_combo, "changed", G_CALLBACK (rotation_changed_cb), app);
  gtk_table_attach (GTK_TABLE (table), app->rotation_combo, 1, 2, 3, 4,
                    GTK_FILL | GTK_EXPAND, 0, 0, 0);

  /* Primary */
  app->primary_check = gtk_check_button_new_with_mnemonic (_("_Primary display"));
  g_signal_connect (app->primary_check, "toggled", G_CALLBACK (primary_toggled_cb), app);
  gtk_table_attach (GTK_TABLE (table), app->primary_check, 0, 2, 4, 5,
                    GTK_FILL | GTK_EXPAND, 0, 0, 0);

  g_signal_connect (dialog, "response", G_CALLBACK (dialog_response_cb), app);

  update_output_controls (app);
  gtk_widget_show_all (dialog);
  return dialog;
}

int
main (int argc, char *argv[])
{
  int event_base, error_base;
  int major = 0, minor = 0;
  DisplayApp app;

  bindtextdomain (GETTEXT_PACKAGE, GNOMELOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);

  gnome_program_init ("gnome-display-properties", VERSION,
                      LIBGNOMEUI_MODULE, argc, argv,
                      GNOME_PARAM_APP_DATADIR, GNOMECC_DATA_DIR,
                      NULL);

  memset (&app, 0, sizeof (app));
  app.display = gdk_display_get_default ();
  app.xdisplay = gdk_x11_display_get_xdisplay (app.display);
  app.screen = gdk_display_get_default_screen (app.display);
  app.xroot = gdk_x11_drawable_get_xid (GDK_DRAWABLE (gdk_screen_get_root_window (app.screen)));
  app.drag_index = -1;

  if (!XRRQueryExtension (app.xdisplay, &event_base, &error_base) ||
      XRRQueryVersion (app.xdisplay, &major, &minor) == 0)
    {
      GtkWidget *msg = gtk_message_dialog_new (
        NULL, GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
        _("The X Server does not support the XRandR extension. Runtime resolution changes to the display size are not available."));
      gtk_dialog_run (GTK_DIALOG (msg));
      gtk_widget_destroy (msg);
      return 0;
    }

  if (major < 1 || (major == 1 && minor < 2))
    {
      GtkWidget *msg = gtk_message_dialog_new (
        NULL, GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
        _("XRandR version 1.2 or newer is required for multi-monitor display configuration."));
      gtk_dialog_run (GTK_DIALOG (msg));
      gtk_widget_destroy (msg);
      return 0;
    }

  app.rr_major = major;
  app.rr_minor = minor;
  app.res_widths = g_array_new (FALSE, FALSE, sizeof (int));
  app.res_heights = g_array_new (FALSE, FALSE, sizeof (int));
  app.rate_values = g_array_new (FALSE, FALSE, sizeof (int));
  app.rot_values = g_array_new (FALSE, FALSE, sizeof (Rotation));

  read_randr_outputs (&app, FALSE);
  build_ui (&app);

  gtk_main ();

  free_outputs (&app);
  g_array_free (app.res_widths, TRUE);
  g_array_free (app.res_heights, TRUE);
  g_array_free (app.rate_values, TRUE);
  g_array_free (app.rot_values, TRUE);
  return 0;
}
