/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 2 -*- */
/* GNOME Volume Applet
 * Copyright (C) 2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * applet.c: the main applet
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <string.h>

#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>
#include <gconf/gconf-client.h>
#include <libgnomeui/gnome-help.h>

#include "applet.h"
#include "keys.h"
#include "preferences.h"

#define IS_PANEL_HORIZONTAL(o) \
  (o == PANEL_APPLET_ORIENT_UP || o == PANEL_APPLET_ORIENT_DOWN)

static void	gnome_volume_applet_class_init	(GnomeVolumeAppletClass *klass);
static void	gnome_volume_applet_init	(GnomeVolumeApplet *applet);
static void	gnome_volume_applet_dispose	(GObject   *object);

static void	gnome_volume_applet_popup_dock	(GnomeVolumeApplet *applet);
static void	gnome_volume_applet_popdown_dock (GnomeVolumeApplet *applet);

static gboolean	gnome_volume_applet_scroll	(GtkWidget *widget,
						 GdkEventScroll *event);
static gboolean	gnome_volume_applet_button	(GtkWidget *widget,
						 GdkEventButton *event);
static gboolean	gnome_volume_applet_key		(GtkWidget *widget,
						 GdkEventKey *event);

static void	gnome_volume_applet_background	(PanelApplet *panel_applet,
						 PanelAppletBackgroundType type,
						 GdkColor  *colour,
						 GdkPixmap *pixmap);
static void	gnome_volume_applet_orientation	(PanelApplet *applet,
						 PanelAppletOrient orient);
static void	gnome_volume_applet_size	(PanelApplet *applet,
						 guint      size);

static void	gnome_volume_applet_refresh	(GnomeVolumeApplet *applet,
						 gboolean           force_refresh);
static void	cb_mixer			(GvaMixer *mixer,
						 gpointer  data);

static void	cb_volume			(GtkAdjustment *adj,
						 gpointer   data);

static void	cb_gconf			(GConfClient     *client,
						 guint            connection_id,
						 GConfEntry      *entry,
						 gpointer         data);

static void	cb_verb				(BonoboUIComponent *uic,
						 gpointer   data,
						 const gchar *verbname);

static void	cb_ui_event			(BonoboUIComponent *comp,
						 const gchar       *path,
						 Bonobo_UIComponent_EventType type,
						 const gchar       *state_string,
						 gpointer           data);
static void	cb_theme_change                (GtkIconTheme *icon_theme,
						gpointer      data);

static const gchar *const icon_names[GNOME_VOLUME_APPLET_NUM_ICONS] = {
  "stock_volume-mute",
  "stock_volume-0",
  "stock_volume-min",
  "stock_volume-med",
  "stock_volume-max"
};

G_DEFINE_TYPE (GnomeVolumeApplet, gnome_volume_applet, PANEL_TYPE_APPLET)

static void
init_pixbufs (GnomeVolumeApplet *applet)
{
  gint n;

  for (n = 0; n < GNOME_VOLUME_APPLET_NUM_ICONS; n++) {
    g_clear_object (&applet->pixbufs[n]);
    applet->pixbufs[n] = gtk_icon_theme_load_icon (
      	    applet->icon_theme,
      	    icon_names[n],
      	    panel_applet_get_size (&applet->parent),
      	    0,
      	    NULL);
    if (applet->pixbufs[n] &&
	gtk_widget_get_default_direction () == GTK_TEXT_DIR_RTL) {
      GdkPixbuf *flipped = gdk_pixbuf_flip (applet->pixbufs[n], TRUE);

      g_object_unref (applet->pixbufs[n]);
      applet->pixbufs[n] = flipped;
    }
  }
}

static void
gnome_volume_applet_class_init (GnomeVolumeAppletClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *gtkwidget_class = GTK_WIDGET_CLASS (klass);
  PanelAppletClass *panelapplet_class = PANEL_APPLET_CLASS (klass);

  gobject_class->dispose = gnome_volume_applet_dispose;
  gtkwidget_class->key_press_event = gnome_volume_applet_key;
  gtkwidget_class->button_press_event = gnome_volume_applet_button;
  gtkwidget_class->scroll_event = gnome_volume_applet_scroll;
  panelapplet_class->change_orient = gnome_volume_applet_orientation;
  panelapplet_class->change_size = gnome_volume_applet_size;
  panelapplet_class->change_background = gnome_volume_applet_background;

  /* FIXME:
   * - style-set.
   */
}

static void
gnome_volume_applet_init (GnomeVolumeApplet *applet)
{
  GtkWidget *image;
  GtkTooltips *tooltips;

  applet->client = gconf_client_get_default ();
  applet->mixer = NULL;
  applet->track = NULL;
  applet->lock = FALSE;
  applet->adjustment = GTK_ADJUSTMENT (g_object_ref_sink (gtk_adjustment_new (0, 0, 100, 2, 10, 0)));
  g_signal_connect (applet->adjustment, "value-changed",
		    G_CALLBACK (cb_volume), applet);
  applet->state = -1;
  applet->prefs = NULL;
  applet->icon_theme = gtk_icon_theme_get_default ();

  /* init pixbufs */
  init_pixbufs (applet);

  /* icon (our main UI) */
  image = gtk_image_new ();
  applet->image = GTK_IMAGE (image);
  gtk_container_add (GTK_CONTAINER (applet), image);
  gtk_widget_show (image);
  gtk_window_set_default_icon_name ("volume-knob");

  /* dock window (expanded UI) */
  applet->pop = FALSE;

  /* tooltip over applet */
  tooltips = gtk_tooltips_new ();
  gtk_tooltips_set_tip (tooltips, GTK_WIDGET (applet),
			_("Volume Control"), NULL);

  /* handle icon theme changes */
  g_signal_connect (G_OBJECT (applet->icon_theme),
		    "changed", G_CALLBACK (cb_theme_change),
		    applet);

  /* other stuff */
  panel_applet_add_preferences (PANEL_APPLET (applet),
				"/schemas/apps/mixer_applet/prefs",
				NULL);
  panel_applet_set_flags (PANEL_APPLET (applet),
			  PANEL_APPLET_EXPAND_MINOR);
}

static const MixerDevice *
current_device (GnomeVolumeApplet *applet)
{
  return applet->mixer ?
      gva_mixer_get_device (applet->mixer, applet->kind, applet->track) : NULL;
}

static void
read_settings (GnomeVolumeApplet *applet)
{
  gchar *element;

  element = panel_applet_gconf_get_string (PANEL_APPLET (applet),
					   GNOME_VOLUME_APPLET_KEY_ACTIVE_ELEMENT,
					   NULL);
  applet->kind = g_strcmp0 (element, GNOME_VOLUME_APPLET_ELEMENT_RECORDING) ?
      MIXER_PLAYBACK : MIXER_RECORDING;
  g_free (element);

  g_free (applet->track);
  applet->track = panel_applet_gconf_get_string (PANEL_APPLET (applet),
						 GNOME_VOLUME_APPLET_KEY_ACTIVE_TRACK,
						 NULL);
}

void
gnome_volume_applet_setup (GnomeVolumeApplet *applet)
{
  BonoboUIComponent *component;
  static const BonoboUIVerb verbs[] = {
    BONOBO_UI_UNSAFE_VERB ("RunMixer", cb_verb),
    BONOBO_UI_UNSAFE_VERB ("Mute",     cb_verb),
    BONOBO_UI_UNSAFE_VERB ("Help",     cb_verb),
    BONOBO_UI_UNSAFE_VERB ("About",    cb_verb),
    BONOBO_UI_UNSAFE_VERB ("Pref",     cb_verb),
    BONOBO_UI_VERB_END
  };
  gchar *key;

  read_settings (applet);
  applet->mixer = gva_mixer_new ();
  g_signal_connect (applet->mixer, "changed", G_CALLBACK (cb_mixer), applet);

  gnome_volume_applet_orientation (PANEL_APPLET (applet),
				   panel_applet_get_orient (PANEL_APPLET (applet)));

  /* menu - done here because bonobo is intialized now */
  panel_applet_setup_menu_from_file (PANEL_APPLET (applet), 
				     DATADIR,
				     "GNOME_MixerApplet.xml",
				     NULL, verbs, applet);
  component = panel_applet_get_popup_component (PANEL_APPLET (applet));
  g_signal_connect (component, "ui-event", G_CALLBACK (cb_ui_event), applet);

  gnome_volume_applet_refresh (applet, FALSE);

  /* gconf. The panel already follows the folder of the applet's settings. */
  key = panel_applet_get_preferences_key (PANEL_APPLET (applet));
  if (key)
    applet->notify_id = gconf_client_notify_add (applet->client, key,
						 cb_gconf, applet, NULL, NULL);
  g_free (key);

  gtk_widget_show (GTK_WIDGET (applet));
}

static void
gnome_volume_applet_dispose (GObject *object)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (object);
  gint n;

  gnome_volume_applet_popdown_dock (applet);

  if (applet->notify_id) {
    gconf_client_notify_remove (applet->client, applet->notify_id);
    applet->notify_id = 0;
  }
  g_clear_object (&applet->client);

  if (applet->mixer) {
    g_signal_handlers_disconnect_by_data (applet->mixer, applet);
    g_clear_object (&applet->mixer);
  }

  if (applet->prefs)
    gtk_widget_destroy (applet->prefs);

  if (applet->dock) {
    gtk_widget_destroy (GTK_WIDGET (applet->dock));
    applet->dock = NULL;
  }

  if (applet->adjustment) {
    g_signal_handlers_disconnect_by_data (applet->adjustment, applet);
    g_clear_object (&applet->adjustment);
  }

  if (applet->icon_theme) {
    g_signal_handlers_disconnect_by_data (applet->icon_theme, applet);
    applet->icon_theme = NULL;
  }

  for (n = 0; n < GNOME_VOLUME_APPLET_NUM_ICONS; n++)
    g_clear_object (&applet->pixbufs[n]);

  g_clear_pointer (&applet->track, g_free);

  G_OBJECT_CLASS (gnome_volume_applet_parent_class)->dispose (object);
}

/*
 * get position that the dock should get based on applet position.
 */

static void
gnome_volume_applet_get_dock_position (GnomeVolumeApplet *applet,
				       gint *_x, gint *_y)
{
  GtkWidget *widget = GTK_WIDGET (applet);
  GdkScreen *screen;
  GdkRectangle monitor;
  gint monitor_num;
  gint dock_w, dock_h;
  gint x, y;

  gdk_window_get_origin (widget->window, &x, &y);
  dock_w = GTK_WIDGET (applet->dock)->allocation.width;
  dock_h = GTK_WIDGET (applet->dock)->allocation.height;

  switch (panel_applet_get_orient (PANEL_APPLET (applet))) {
    case PANEL_APPLET_ORIENT_DOWN:
      x += widget->allocation.x;
      x -= (dock_w - widget->allocation.width) / 2;
      y += widget->allocation.height + widget->allocation.y;
      break;
    case PANEL_APPLET_ORIENT_UP:
      x += widget->allocation.x;
      x -= (dock_w - widget->allocation.width) / 2;
      y += widget->allocation.y;
      y -= dock_h;
      break;
    case PANEL_APPLET_ORIENT_RIGHT:
      x += widget->allocation.width + widget->allocation.x;
      y += widget->allocation.y;
      y -= (dock_h - widget->allocation.height) / 2;
      break;
    case PANEL_APPLET_ORIENT_LEFT:
      x += widget->allocation.x;
      x -= dock_w;
      y += widget->allocation.y;
      y -= (dock_h - widget->allocation.height) / 2;
      break;
    default:
      g_assert_not_reached ();
  }

  screen = gtk_widget_get_screen (widget);
  monitor_num = gdk_screen_get_monitor_at_window (screen, widget->window);
  gdk_screen_get_monitor_geometry (screen, monitor_num, &monitor);

  x = CLAMP (x, monitor.x, MAX (monitor.x, monitor.x + monitor.width - dock_w));
  y = CLAMP (y, monitor.y, MAX (monitor.y, monitor.y + monitor.height - dock_h));

  *_x = x;
  *_y = y;
}

/*
 * popup (show) or popdown (hide) the dock.
 */

static void
gnome_volume_applet_popup_dock (GnomeVolumeApplet *applet)
{
  GtkWidget *widget = GTK_WIDGET (applet);
  gint x, y;

  /* show (before reposition, so size allocation is done) */
  gtk_widget_show (GTK_WIDGET (applet->dock));

  /* reposition */
  gnome_volume_applet_get_dock_position (applet, &x, &y);
  gtk_window_move (GTK_WINDOW (applet->dock), x, y);

  /* grab input */
  gtk_widget_grab_focus (widget);
  gtk_grab_add (widget);
  gdk_pointer_grab (widget->window, TRUE,
		    GDK_BUTTON_PRESS_MASK |
		    GDK_BUTTON_RELEASE_MASK |
		    GDK_POINTER_MOTION_MASK,
		    NULL, NULL, GDK_CURRENT_TIME);
  gdk_keyboard_grab (widget->window, TRUE, GDK_CURRENT_TIME);

  /* set menu item as active */
  gtk_widget_set_state (GTK_WIDGET (applet), GTK_STATE_SELECTED);

  /* keep state */
  applet->pop = TRUE;
}

static void
gnome_volume_applet_popdown_dock (GnomeVolumeApplet *applet)
{
  GtkWidget *widget = GTK_WIDGET (applet);

  if (!applet->pop)
    return;

  /* release input */
  gdk_keyboard_ungrab (GDK_CURRENT_TIME);
  gdk_pointer_ungrab (GDK_CURRENT_TIME);
  gtk_grab_remove (widget);

  /* hide */
  gtk_widget_hide (GTK_WIDGET (applet->dock));

  /* set menu item as active */
  gtk_widget_set_state (GTK_WIDGET (applet), GTK_STATE_NORMAL);

  /* keep state */
  applet->pop = FALSE;
}

static void
gnome_volume_applet_pop_dock (GnomeVolumeApplet *applet)
{
  if (applet->pop) {
    gnome_volume_applet_popdown_dock (applet);
  } else {
    gnome_volume_applet_popup_dock (applet);
  }
}

/*
 * Toggle mute.
 */

static void
gnome_volume_applet_toggle_mute (GnomeVolumeApplet *applet)
{
  const MixerDevice *device = current_device (applet);

  if (device)
    gva_mixer_set_mute (applet->mixer, device, !device->mute);
}

/*
 * Run g-v-c.
 */

static void
gnome_volume_applet_run_mixer (GnomeVolumeApplet *applet)
{
  GError *error = NULL;

  gdk_spawn_command_line_on_screen (
      gtk_widget_get_screen (GTK_WIDGET (applet)),
      "gnome-volume-control", &error);

  if (error) {
    GtkWidget *dialog;

    dialog = gtk_message_dialog_new (NULL, 0, GTK_MESSAGE_ERROR,
				     GTK_BUTTONS_CLOSE,
				     _("Failed to start Volume Control: %s"),
				     error->message);
    g_signal_connect (dialog, "response",
		      G_CALLBACK (gtk_widget_destroy), NULL);
    gtk_widget_show (dialog);
    g_error_free (error);
  }
}

/*
 * Control events, change volume and so on.
 */

static gboolean
gnome_volume_applet_scroll (GtkWidget      *widget,
			    GdkEventScroll *event)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (widget);

  if (event->type == GDK_SCROLL) {
    switch (event->direction) {
      case GDK_SCROLL_UP:
      case GDK_SCROLL_DOWN: {
        GtkAdjustment *adj = applet->adjustment;

        gtk_adjustment_set_value (adj, adj->value +
	    (event->direction == GDK_SCROLL_UP ? 1 : -1) * adj->step_increment);
        return TRUE;
      }
      default:
        break;
    }
  }

  return GTK_WIDGET_CLASS (gnome_volume_applet_parent_class)->scroll_event (widget, event);
}

static gboolean
gnome_volume_applet_button (GtkWidget      *widget,
			    GdkEventButton *event)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (widget);

  if (event->window != GTK_WIDGET (applet)->window &&
      event->type == GDK_BUTTON_PRESS) {
    gnome_volume_applet_popdown_dock (applet);
    return TRUE;
  } else if (event->window == GTK_WIDGET (applet)->window) {
    switch (event->button) {
      case 1:
        switch (event->type) {
          case GDK_BUTTON_PRESS:
            gnome_volume_applet_pop_dock (applet);
            return TRUE;
          case GDK_2BUTTON_PRESS:
            gnome_volume_applet_popdown_dock (applet);
            gnome_volume_applet_run_mixer (applet);
            return TRUE;
          default:
            break;
        }
        break;
      case 2: /* move */
      case 3: /* menu */
        if (applet->pop) {
          gnome_volume_applet_popdown_dock (applet);
          return TRUE;
        }
        break;
      default:
        break;
    }
  }

  if (GTK_WIDGET_CLASS (gnome_volume_applet_parent_class)->button_press_event)
    return GTK_WIDGET_CLASS (gnome_volume_applet_parent_class)->button_press_event (widget, event);

  return FALSE;
}

static gboolean
gnome_volume_applet_key (GtkWidget   *widget,
			 GdkEventKey *event)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (widget);

  switch (event->keyval) {
    case GDK_KP_Enter:
    case GDK_ISO_Enter:
    case GDK_3270_Enter:
    case GDK_Return:
    case GDK_space:
    case GDK_KP_Space:
      gnome_volume_applet_pop_dock (applet);
      return TRUE;
    case GDK_m:
      if (event->state == GDK_CONTROL_MASK) {
        gnome_volume_applet_toggle_mute (applet);
        return TRUE;
      }
      break;
    case GDK_o:
      if (event->state == GDK_CONTROL_MASK) {
        gnome_volume_applet_run_mixer (applet);
        return TRUE;
      }
      break;
    case GDK_Escape:
      gnome_volume_applet_popdown_dock (applet);
      return TRUE;
    case GDK_Page_Up:
    case GDK_Page_Down:
    case GDK_Up:
    case GDK_Down: {
      GtkAdjustment *adj = applet->adjustment;
      gdouble increment =
	  (event->keyval == GDK_Up || event->keyval == GDK_Down) ?
	  adj->step_increment : adj->page_increment;

      if (event->keyval == GDK_Page_Down || event->keyval == GDK_Down)
        increment = -increment;

      gtk_adjustment_set_value (adj, adj->value + increment);
      return TRUE;
    }
    default:
      break;
  }

  return GTK_WIDGET_CLASS (gnome_volume_applet_parent_class)->key_press_event (widget, event);
}

/*
 * Change orientation or size of panel.
 */

static void
gnome_volume_applet_orientation	(PanelApplet *_applet,
				 PanelAppletOrient orientation)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (_applet);
  GtkWidget *dock;

  if (applet->dock) {
    gnome_volume_applet_popdown_dock (applet);
    /* FIXME:
     * - we need to unset the parent in some way, because else Gtk+
     *    thinks that the child of the applet (image) is us (dock),
     *    which is not the case.
     */
    gtk_widget_destroy (GTK_WIDGET (applet->dock));
  }
  dock = gnome_volume_applet_dock_new (IS_PANEL_HORIZONTAL (orientation) ?
      GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL,
      applet->adjustment);
  /* parent, for signal forwarding */
  gtk_widget_set_parent (dock, GTK_WIDGET (applet));
  applet->dock = GNOME_VOLUME_APPLET_DOCK (dock);

  if (PANEL_APPLET_CLASS (gnome_volume_applet_parent_class)->change_orient)
    PANEL_APPLET_CLASS (gnome_volume_applet_parent_class)->change_orient (_applet, orientation);
}

static void
gnome_volume_applet_size (PanelApplet *applet,
			  guint        size)
{
  init_pixbufs (GNOME_VOLUME_APPLET (applet));
  gnome_volume_applet_refresh (GNOME_VOLUME_APPLET (applet), TRUE);

  if (PANEL_APPLET_CLASS (gnome_volume_applet_parent_class)->change_size)
    PANEL_APPLET_CLASS (gnome_volume_applet_parent_class)->change_size (applet, size);
}

static void
gnome_volume_applet_background (PanelApplet *_applet,
				PanelAppletBackgroundType type,
				GdkColor  *colour,
				GdkPixmap *pixmap)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (_applet);
  GtkRcStyle *rc_style;
  GtkStyle *style;

  /* reset style */
  gtk_widget_set_style (GTK_WIDGET (applet), NULL);
  rc_style = gtk_rc_style_new ();
  gtk_widget_modify_style (GTK_WIDGET (applet), rc_style);
  gtk_rc_style_unref (rc_style);

  switch (type) {
    case PANEL_NO_BACKGROUND:
      break;
    case PANEL_COLOR_BACKGROUND:
      gtk_widget_modify_bg (GTK_WIDGET (applet),
			    GTK_STATE_NORMAL, colour);
      break;
    case PANEL_PIXMAP_BACKGROUND:
      style = gtk_style_copy (GTK_WIDGET (applet)->style);
      if (style->bg_pixmap[GTK_STATE_NORMAL])
        g_object_unref (style->bg_pixmap[GTK_STATE_NORMAL]);
      style->bg_pixmap[GTK_STATE_NORMAL] = g_object_ref (pixmap);
      gtk_widget_set_style (GTK_WIDGET (applet), style);
      g_object_unref (style);
      break;
  }
}

/*
 * Volume changed.
 */

static void
cb_volume (GtkAdjustment *adj,
	   gpointer data)
{
  GnomeVolumeApplet *applet = data;
  const MixerDevice *device = current_device (applet);

  if (applet->lock || !device)
    return;

  gva_mixer_set_volume (applet->mixer, device,
			(guint32) (gtk_adjustment_get_value (adj) + 0.5));
}

/*
 * Show the state of the device.
 */

#define STATE(vol,m) ((vol << 1) | (m ? 1 : 0))

static void
gnome_volume_applet_refresh (GnomeVolumeApplet *applet,
			     gboolean           force_refresh)
{
  BonoboUIComponent *component;
  const MixerDevice *device = current_device (applet);
  gint n, volume;
  gboolean mute;

  volume = device ? (gint) gva_mixer_get_volume (device) : 0;
  mute = !device || device->mute || volume == 0;
  n = CLAMP (4 * volume / 100 + 1, 1, 4);

  if ((STATE (n, mute) != applet->state) || force_refresh) {
    gtk_image_set_from_pixbuf (applet->image, applet->pixbufs[mute ? 0 : n]);

    applet->state = STATE (n, mute);
  }

  applet->lock = TRUE;
  if (volume > 0)
    gtk_adjustment_set_value (applet->adjustment, volume);
  applet->lock = FALSE;

  /* update mute status (bonobo) */
  component = panel_applet_get_popup_component (PANEL_APPLET (applet));
  bonobo_ui_component_set_prop (component,
				"/commands/Mute",
				"state", mute ? "1" : "0", NULL);
}

static void
cb_mixer (GvaMixer *mixer,
	  gpointer  data)
{
  gnome_volume_applet_refresh (GNOME_VOLUME_APPLET (data), FALSE);
}

/*
 * GConf callback.
 */

static void
cb_gconf (GConfClient *client,
	  guint        connection_id,
	  GConfEntry  *entry,
	  gpointer     data)
{
  GnomeVolumeApplet *applet = data;

  read_settings (applet);
  gnome_volume_applet_refresh (applet, FALSE);

  /* if preferences window is open, update */
  if (applet->prefs)
    gnome_volume_applet_preferences_change (
	GNOME_VOLUME_APPLET_PREFERENCES (applet->prefs),
	applet->kind, applet->track);
}

/*
 * bonobo verb callback.
 */

static void
cb_prefs_destroy (GtkWidget *widget,
		  gpointer   data)
{
  GNOME_VOLUME_APPLET (data)->prefs = NULL;
}

static void
cb_verb (BonoboUIComponent *uic,
	 gpointer           data,
	 const gchar       *verbname)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (data);

  if (!strcmp (verbname, "RunMixer")) {
    gnome_volume_applet_run_mixer (applet);
  } else if (!strcmp (verbname, "Help")) {
    GError *error = NULL;

    gnome_help_display_on_screen ("mixer_applet2", NULL,
				  gtk_widget_get_screen (GTK_WIDGET (applet)),
				  &error);

    if (error) {
      GtkWidget *dialog;

      dialog = gtk_message_dialog_new (NULL, 0, GTK_MESSAGE_ERROR,
				       GTK_BUTTONS_CLOSE,
				       _("Failed to display help: %s"),
				       error->message);
      g_signal_connect (dialog, "response",
			G_CALLBACK (gtk_widget_destroy), NULL);
      gtk_widget_show (dialog);
      g_error_free (error);
    }
  } else if (!strcmp (verbname, "About")) {
	  
    const gchar *authors[] = { "Ronald Bultje <rbultje@ronald.bitfreak.net>",
			     NULL };

    gtk_show_about_dialog (NULL,
		"name",		_("Volume Applet"),
		"version",	VERSION,
		"copyright",	"\xC2\xA9 2004 Ronald Bultje",
		"comments",	_("A GNOME volume control applet"),
		"authors",	authors,
		"translator-credits",	_("translator-credits"),
		"logo-icon-name",	"volume-knob",
		NULL);

  } else if (!strcmp (verbname, "Pref")) {
    if (applet->prefs)
      return;

    applet->prefs = gnome_volume_applet_preferences_new (PANEL_APPLET (applet),
							 applet->mixer,
							 applet->kind,
							 applet->track);
    g_signal_connect (applet->prefs, "destroy",
		      G_CALLBACK (cb_prefs_destroy), applet);
    gtk_widget_show (applet->prefs);
  } else {
    g_warning ("Unknown bonobo command '%s'", verbname);
  }
}

static void
cb_ui_event (BonoboUIComponent *comp,
	     const gchar       *verbname,
	     Bonobo_UIComponent_EventType type,
	     const gchar       *state_string,
	     gpointer           data)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (data);

  if (!strcmp (verbname, "Mute")) {
    /* mute will have a value of 4 without the ? TRUE : FALSE bit... */
    gboolean mute = applet->state & 1,
             want_mute = !strcmp (state_string, "1") ? TRUE : FALSE;

    if (mute != want_mute)
      gnome_volume_applet_toggle_mute (applet);
  } else {
    g_warning ("Unknown bonobo command '%s'", verbname);
  }
}

static void
cb_theme_change (GtkIconTheme *icon_theme,
		 gpointer data)
{
  GnomeVolumeApplet *applet = GNOME_VOLUME_APPLET (data);

  init_pixbufs (applet);
  gnome_volume_applet_refresh (applet, TRUE);
}
