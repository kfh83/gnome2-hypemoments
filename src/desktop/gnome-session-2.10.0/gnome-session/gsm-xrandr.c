#include <config.h>

#include <gconf/gconf-client.h>

#include "gsm-xrandr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <X11/extensions/Xrandr.h>

/* -------------------------------------------------------------------------
 * XRandR 1.2+ multi-monitor restoration from $XDG_CONFIG_HOME/monitors.xml
 * (compatible with GNOME 2.24+ monitors.xml format)
 * ------------------------------------------------------------------------- */

typedef struct {
  char *name;
  gboolean enabled;
  int width;
  int height;
  int rate;
  int x;
  int y;
  Rotation rotation;
  gboolean primary;
} SavedOutput;

typedef struct {
  gboolean clone;
  GPtrArray *outputs; /* SavedOutput* */
} SavedConfig;

static void
saved_output_free (SavedOutput *o)
{
  if (!o)
    return;
  g_free (o->name);
  g_free (o);
}

static void
saved_config_free (SavedConfig *c)
{
  if (!c)
    return;
  if (c->outputs)
    {
      guint i;
      for (i = 0; i < c->outputs->len; i++)
        saved_output_free (g_ptr_array_index (c->outputs, i));
      g_ptr_array_free (c->outputs, TRUE);
    }
  g_free (c);
}

typedef struct {
  GPtrArray *configs; /* SavedConfig* */
  SavedConfig *cur_config;
  SavedOutput *cur_output;
  char *cur_elem;
} MonitorsParser;

static Rotation
parse_rotation (const char *text)
{
  if (g_strcmp0 (text, "left") == 0)
    return RR_Rotate_90;
  if (g_strcmp0 (text, "upside_down") == 0 || g_strcmp0 (text, "inverted") == 0)
    return RR_Rotate_180;
  if (g_strcmp0 (text, "right") == 0)
    return RR_Rotate_270;
  return RR_Rotate_0;
}

static void
monitors_start_element (GMarkupParseContext *ctx,
                        const gchar         *element_name,
                        const gchar        **attribute_names,
                        const gchar        **attribute_values,
                        gpointer             user_data,
                        GError             **error)
{
  MonitorsParser *p = user_data;

  g_free (p->cur_elem);
  p->cur_elem = g_strdup (element_name);

  if (strcmp (element_name, "configuration") == 0)
    {
      p->cur_config = g_new0 (SavedConfig, 1);
      p->cur_config->outputs = g_ptr_array_new ();
    }
  else if (strcmp (element_name, "output") == 0 && p->cur_config != NULL)
    {
      int i;
      p->cur_output = g_new0 (SavedOutput, 1);
      p->cur_output->rotation = RR_Rotate_0;
      for (i = 0; attribute_names[i] != NULL; i++)
        {
          if (strcmp (attribute_names[i], "name") == 0)
            {
              g_free (p->cur_output->name);
              p->cur_output->name = g_strdup (attribute_values[i]);
            }
        }
    }
}

static void
monitors_end_element (GMarkupParseContext *ctx,
                      const gchar         *element_name,
                      gpointer             user_data,
                      GError             **error)
{
  MonitorsParser *p = user_data;

  if (strcmp (element_name, "output") == 0 && p->cur_output != NULL)
    {
      if (p->cur_config != NULL && p->cur_output->name != NULL)
        g_ptr_array_add (p->cur_config->outputs, p->cur_output);
      else
        saved_output_free (p->cur_output);
      p->cur_output = NULL;
    }
  else if (strcmp (element_name, "configuration") == 0 && p->cur_config != NULL)
    {
      g_ptr_array_add (p->configs, p->cur_config);
      p->cur_config = NULL;
    }

  g_free (p->cur_elem);
  p->cur_elem = NULL;
}

static void
monitors_text (GMarkupParseContext *ctx,
               const gchar         *text,
               gsize                text_len,
               gpointer             user_data,
               GError             **error)
{
  MonitorsParser *p = user_data;
  char *val;

  if (!p->cur_elem)
    return;

  val = g_strstrip (g_strndup (text, text_len));
  if (val[0] == '\0')
    {
      g_free (val);
      return;
    }

  if (p->cur_output != NULL)
    {
      if (strcmp (p->cur_elem, "width") == 0)
        {
          p->cur_output->width = atoi (val);
          if (p->cur_output->width > 0)
            p->cur_output->enabled = TRUE;
        }
      else if (strcmp (p->cur_elem, "height") == 0)
        {
          p->cur_output->height = atoi (val);
          if (p->cur_output->height > 0)
            p->cur_output->enabled = TRUE;
        }
      else if (strcmp (p->cur_elem, "rate") == 0)
        p->cur_output->rate = atoi (val);
      else if (strcmp (p->cur_elem, "x") == 0)
        p->cur_output->x = atoi (val);
      else if (strcmp (p->cur_elem, "y") == 0)
        p->cur_output->y = atoi (val);
      else if (strcmp (p->cur_elem, "rotation") == 0)
        p->cur_output->rotation = parse_rotation (val);
      else if (strcmp (p->cur_elem, "primary") == 0)
        p->cur_output->primary = (strcmp (val, "yes") == 0 || strcmp (val, "true") == 0);
    }
  else if (p->cur_config != NULL && strcmp (p->cur_elem, "clone") == 0)
    {
      p->cur_config->clone = (strcmp (val, "yes") == 0 || strcmp (val, "true") == 0);
    }

  g_free (val);
}

static GPtrArray *
load_monitors_xml (void)
{
  char *path;
  char *contents = NULL;
  gsize len = 0;
  MonitorsParser parser = { 0 };
  GMarkupParser mp = {
    monitors_start_element,
    monitors_end_element,
    monitors_text,
    NULL,
    NULL
  };
  GMarkupParseContext *ctx;

  path = g_build_filename (g_get_user_config_dir (), "monitors.xml", NULL);
  if (!g_file_get_contents (path, &contents, &len, NULL))
    {
      g_free (path);
      return NULL;
    }
  g_free (path);

  parser.configs = g_ptr_array_new ();
  ctx = g_markup_parse_context_new (&mp, 0, &parser, NULL);
  g_markup_parse_context_parse (ctx, contents, (gssize) len, NULL);
  g_markup_parse_context_end_parse (ctx, NULL);
  g_markup_parse_context_free (ctx);
  g_free (contents);
  g_free (parser.cur_elem);
  saved_output_free (parser.cur_output);
  saved_config_free (parser.cur_config);

  return parser.configs;
}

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

static RRMode
find_best_output_mode (XRRScreenResources *res,
                       XRROutputInfo      *out_info,
                       int                 width,
                       int                 height,
                       int                 rate)
{
  RRMode best = None;
  int best_rate_diff = G_MAXINT;
  int i;

  for (i = 0; i < out_info->nmode; i++)
    {
      const XRRModeInfo *m = find_mode_info (res, out_info->modes[i]);
      int hz, diff;
      if (!m)
        continue;
      if ((int) m->width != width || (int) m->height != height)
        continue;
      hz = mode_refresh_hz (m);
      diff = (rate > 0) ? ABS (hz - rate) : -hz;
      if (best == None || diff < best_rate_diff)
        {
          best = m->id;
          best_rate_diff = diff;
        }
    }
  return best;
}

typedef struct {
  RROutput output;
  XRROutputInfo *info;
  SavedOutput *saved;
  RRMode mode;
  int eff_w;
  int eff_h;
  RRCrtc assigned_crtc;
} PlanOutput;

static gboolean
assign_crtcs_rec (PlanOutput *plans, int n_plans, int idx, GArray *used_crtcs)
{
  int i;
  guint j;

  if (idx >= n_plans)
    return TRUE;

  if (!plans[idx].saved->enabled || plans[idx].mode == None)
    {
      plans[idx].assigned_crtc = None;
      return assign_crtcs_rec (plans, n_plans, idx + 1, used_crtcs);
    }

  for (i = 0; i < plans[idx].info->ncrtc; i++)
    {
      RRCrtc cand = plans[idx].info->crtcs[i];
      gboolean taken = FALSE;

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

      plans[idx].assigned_crtc = cand;
      g_array_append_val (used_crtcs, cand);
      if (assign_crtcs_rec (plans, n_plans, idx + 1, used_crtcs))
        return TRUE;
      g_array_remove_index (used_crtcs, used_crtcs->len - 1);
      plans[idx].assigned_crtc = None;
    }

  return FALSE;
}

static gboolean
apply_randr12_config (Display *xdisplay,
                      Window   xroot,
                      int      major,
                      int      minor)
{
  XRRScreenResources *res = NULL;
  GPtrArray *configs;
  GPtrArray *connected_names;
  GArray *connected_ids;
  GPtrArray *connected_infos;
  SavedConfig *match = NULL;
  int i;
  guint ci, oi;

  configs = load_monitors_xml ();
  if (!configs || configs->len == 0)
    {
      if (configs)
        g_ptr_array_free (configs, TRUE);
      return FALSE;
    }

  if (major > 1 || minor >= 3)
    res = XRRGetScreenResourcesCurrent (xdisplay, xroot);
  else
    res = XRRGetScreenResources (xdisplay, xroot);

  if (!res)
    {
      for (ci = 0; ci < configs->len; ci++)
        saved_config_free (g_ptr_array_index (configs, ci));
      g_ptr_array_free (configs, TRUE);
      return FALSE;
    }

  connected_names = g_ptr_array_new ();
  connected_ids = g_array_new (FALSE, FALSE, sizeof (RROutput));
  connected_infos = g_ptr_array_new ();

  for (i = 0; i < res->noutput; i++)
    {
      XRROutputInfo *oi_info = XRRGetOutputInfo (xdisplay, res, res->outputs[i]);
      if (oi_info && oi_info->connection == RR_Connected && oi_info->nmode > 0)
        {
          g_ptr_array_add (connected_names, oi_info->name);
          g_array_append_val (connected_ids, res->outputs[i]);
          g_ptr_array_add (connected_infos, oi_info);
        }
      else if (oi_info)
        {
          XRRFreeOutputInfo (oi_info);
        }
    }

  /* Find a saved configuration matching the exact set of connected outputs. */
  for (ci = 0; ci < configs->len; ci++)
    {
      SavedConfig *cfg = g_ptr_array_index (configs, ci);
      gboolean all_found = TRUE;

      if (cfg->outputs->len != connected_names->len)
        continue;

      for (oi = 0; oi < connected_names->len; oi++)
        {
          const char *name = g_ptr_array_index (connected_names, oi);
          guint k;
          gboolean found = FALSE;
          for (k = 0; k < cfg->outputs->len; k++)
            {
              SavedOutput *so = g_ptr_array_index (cfg->outputs, k);
              if (g_strcmp0 (so->name, name) == 0)
                {
                  found = TRUE;
                  break;
                }
            }
          if (!found)
            {
              all_found = FALSE;
              break;
            }
        }

      if (all_found)
        {
          match = cfg;
          break;
        }
    }

  if (match != NULL && connected_names->len > 0)
    {
      int n = (int) connected_names->len;
      PlanOutput *plans = g_new0 (PlanOutput, n);
      GArray *used_crtcs = g_array_new (FALSE, FALSE, sizeof (RRCrtc));
      int min_x = G_MAXINT, min_y = G_MAXINT;
      int max_x = 0, max_y = 0;
      int n_enabled = 0;
      int min_w = 0, min_h = 0, max_w = 0, max_h = 0;
      RROutput primary_out = None;

      for (i = 0; i < n; i++)
        {
          const char *name = g_ptr_array_index (connected_names, i);
          guint k;

          plans[i].output = g_array_index (connected_ids, RROutput, i);
          plans[i].info = g_ptr_array_index (connected_infos, i);
          for (k = 0; k < match->outputs->len; k++)
            {
              SavedOutput *so = g_ptr_array_index (match->outputs, k);
              if (g_strcmp0 (so->name, name) == 0)
                {
                  plans[i].saved = so;
                  break;
                }
            }

          if (plans[i].saved && plans[i].saved->enabled)
            {
              plans[i].mode = find_best_output_mode (res, plans[i].info,
                                                     plans[i].saved->width,
                                                     plans[i].saved->height,
                                                     plans[i].saved->rate);
              if (plans[i].mode != None)
                {
                  if (plans[i].saved->rotation & (RR_Rotate_90 | RR_Rotate_270))
                    {
                      plans[i].eff_w = plans[i].saved->height;
                      plans[i].eff_h = plans[i].saved->width;
                    }
                  else
                    {
                      plans[i].eff_w = plans[i].saved->width;
                      plans[i].eff_h = plans[i].saved->height;
                    }
                  if (plans[i].saved->x < min_x)
                    min_x = plans[i].saved->x;
                  if (plans[i].saved->y < min_y)
                    min_y = plans[i].saved->y;
                  n_enabled++;
                  if (plans[i].saved->primary)
                    primary_out = plans[i].output;
                }
            }
        }

      if (n_enabled > 0 && assign_crtcs_rec (plans, n, 0, used_crtcs))
        {
          for (i = 0; i < n; i++)
            {
              if (plans[i].assigned_crtc != None)
                {
                  int rx = plans[i].saved->x - min_x + plans[i].eff_w;
                  int ry = plans[i].saved->y - min_y + plans[i].eff_h;
                  if (rx > max_x) max_x = rx;
                  if (ry > max_y) max_y = ry;
                }
            }

          XRRGetScreenSizeRange (xdisplay, xroot, &min_w, &min_h, &max_w, &max_h);
          if (max_x >= min_w && max_y >= min_h && max_x <= max_w && max_y <= max_h)
            {
              int mm_w = (int) ((25.4 * max_x) / 96.0 + 0.5);
              int mm_h = (int) ((25.4 * max_y) / 96.0 + 0.5);

              gdk_error_trap_push ();
              XGrabServer (xdisplay);

              /* Disable active CRTCs before resizing virtual screen. */
              for (i = 0; i < res->ncrtc; i++)
                {
                  XRRSetCrtcConfig (xdisplay, res, res->crtcs[i], CurrentTime,
                                    0, 0, None, RR_Rotate_0, NULL, 0);
                }

              XRRSetScreenSize (xdisplay, xroot, max_x, max_y, mm_w, mm_h);

              for (i = 0; i < n; i++)
                {
                  if (plans[i].assigned_crtc != None)
                    {
                      XRRSetCrtcConfig (xdisplay, res, plans[i].assigned_crtc,
                                        CurrentTime,
                                        plans[i].saved->x - min_x,
                                        plans[i].saved->y - min_y,
                                        plans[i].mode,
                                        plans[i].saved->rotation,
                                        &plans[i].output, 1);
                    }
                }

              if ((major > 1 || minor >= 3) && primary_out != None)
                XRRSetOutputPrimary (xdisplay, xroot, primary_out);

              XUngrabServer (xdisplay);
              XSync (xdisplay, False);
              gdk_error_trap_pop ();
            }
        }

      g_array_free (used_crtcs, TRUE);
      g_free (plans);
    }

  for (oi = 0; oi < connected_infos->len; oi++)
    XRRFreeOutputInfo (g_ptr_array_index (connected_infos, oi));
  g_ptr_array_free (connected_infos, TRUE);
  g_ptr_array_free (connected_names, TRUE);
  g_array_free (connected_ids, TRUE);
  XRRFreeScreenResources (res);

  for (ci = 0; ci < configs->len; ci++)
    saved_config_free (g_ptr_array_index (configs, ci));
  g_ptr_array_free (configs, TRUE);

  return match != NULL;
}

/* -------------------------------------------------------------------------
 * Legacy XRandR 1.1 fallback (only used on RandR 1.1 servers)
 * ------------------------------------------------------------------------- */

static gboolean
get_resolution (GConfClient *client, int screen, char *keys[], int *width, int *height)
{
  int i;
  char *key;
  char *val;
  int w, h;

  val = NULL;
  for (i = 0; keys[i] != NULL; i++)
    {
      key = g_strdup_printf ("%s/%d/resolution", keys[i], screen);
      val = gconf_client_get_string (client, key, NULL);
      g_free (key);

      if (val != NULL)
        break;
    }

  if (val == NULL)
    return FALSE;

  i = sscanf (val, "%dx%d", &w, &h);
  g_free (val);
  if (i != 2)
    return FALSE;

  *width = w;
  *height = h;

  return TRUE;
}

static int
get_rate (GConfClient *client, int screen, char *keys[])
{
  int i;
  char *key;
  GConfValue *val;

  for (i = 0; keys[i] != NULL; i++)
    {
      int rate = 0;

      key = g_strdup_printf ("%s/%d/rate", keys[i], screen);
      val = gconf_client_get (client, key, NULL);
      g_free (key);

      if (val == NULL)
        continue;

      if (val->type == GCONF_VALUE_INT)
        rate = gconf_value_get_int (val);
      gconf_value_free (val);
      return rate;
    }

  return 0;
}

static int
find_closest_size (XRRScreenSize *sizes, int nsizes, int width, int height)
{
  int closest;
  int closest_width, closest_height;
  int i;

  if (nsizes <= 0)
    return -1;

  closest = 0;
  closest_width = sizes[0].width;
  closest_height = sizes[0].height;
  for (i = 1; i < nsizes; i++)
    {
      if (ABS (sizes[i].width - width) < ABS (closest_width - width) ||
          (sizes[i].width == closest_width &&
           ABS (sizes[i].height - height) < ABS (closest_height - height)))
        {
          closest = i;
          closest_width = sizes[i].width;
          closest_height = sizes[i].height;
        }
    }

  return closest;
}

void
gsm_set_display_properties (void)
{
  GdkDisplay *display;
  Display *xdisplay;
  int major, minor;
  int event_base, error_base;
  int n_screens;
  GdkScreen *screen;
  GdkWindow *root_window;
  int i;

  display = gdk_display_get_default ();
  xdisplay = gdk_x11_display_get_xdisplay (display);

  /* Check if XRandR is supported on the display */
  if (!XRRQueryExtension (xdisplay, &event_base, &error_base) ||
      XRRQueryVersion (xdisplay, &major, &minor) == 0)
    return;

  if (major < 1 || (major == 1 && minor < 1))
    {
      g_message ("Display has unsupported version of XRandR (%d.%d), not setting resolution.", major, minor);
      return;
    }

  n_screens = gdk_display_get_n_screens (display);

  /* On XRandR 1.2+, use per-output monitors.xml restoration and never call
   * legacy XRRSetScreenConfigAndRate which collapses multi-monitor layouts. */
  if (major > 1 || minor >= 2)
    {
      for (i = 0; i < n_screens; i++)
        {
          screen = gdk_display_get_screen (display, i);
          root_window = gdk_screen_get_root_window (screen);
          apply_randr12_config (xdisplay,
                                gdk_x11_drawable_get_xid (GDK_DRAWABLE (root_window)),
                                major, minor);
        }

      gdk_display_sync (display);
      while (gtk_events_pending ())
        gtk_main_iteration ();
      return;
    }

  /* Legacy XRandR 1.1 path */
  {
    int width, height, rate;
    GConfClient *client;
#ifdef HOST_NAME_MAX
    char hostname[HOST_NAME_MAX + 1];
#else
    char hostname[256];
#endif
    char *specific_path = NULL;
    char *keys[3];

    client = gconf_client_get_default ();

    i = 0;
    if (gethostname (hostname, sizeof (hostname)) == 0)
      {
        specific_path = g_strconcat ("/desktop/gnome/screen/", hostname, NULL);
        keys[i++] = specific_path;
      }
    keys[i++] = "/desktop/gnome/screen/default";
    keys[i] = NULL;

    for (i = 0; i < n_screens; i++)
      {
        screen = gdk_display_get_screen (display, i);
        root_window = gdk_screen_get_root_window (screen);

        if (get_resolution (client, i, keys, &width, &height))
          {
            XRRScreenSize *sizes;
            int nsizes, j;
            int closest;
            short *rates;
            int nrates;
            int current_size;
            short current_rate;
            XRRScreenConfiguration *config;
            Rotation current_rotation;

            config = XRRGetScreenInfo (xdisplay, gdk_x11_drawable_get_xid (GDK_DRAWABLE (root_window)));
            if (config == NULL)
              continue;

            rate = get_rate (client, i, keys);

            sizes = XRRConfigSizes (config, &nsizes);
            closest = find_closest_size (sizes, nsizes, width, height);
            if (closest < 0)
              {
                XRRFreeScreenConfigInfo (config);
                continue;
              }

            rates = XRRConfigRates (config, closest, &nrates);
            for (j = 0; j < nrates; j++)
              {
                if (rates[j] == rate)
                  break;
              }
            if (j == nrates)
              rate = 0;

            current_size = XRRConfigCurrentConfiguration (config, &current_rotation);
            current_rate = XRRConfigCurrentRate (config);

            if (closest != current_size ||
                (rate != 0 && rate != current_rate))
              {
                XRRSetScreenConfigAndRate (xdisplay,
                                           config,
                                           gdk_x11_drawable_get_xid (GDK_DRAWABLE (root_window)),
                                           closest,
                                           current_rotation,
                                           rate,
                                           GDK_CURRENT_TIME);
              }

            XRRFreeScreenConfigInfo (config);
          }
      }

    g_object_unref (client);
    g_free (specific_path);
  }

  /* We need to make sure we process the screen resize event. */
  gdk_display_sync (display);
  while (gtk_events_pending ())
    gtk_main_iteration ();
}
