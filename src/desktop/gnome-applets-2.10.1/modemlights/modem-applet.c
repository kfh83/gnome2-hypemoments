/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 2 -*- */
/* Copyright (C) 2004 Carlos Garnacho
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307, USA.
 *
 * Authors: Carlos Garnacho Parro  <carlosg@gnome.org>
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <panel-applet.h>
#include <glade/glade.h>

#include "dial-up.h"
#include "modem-applet.h"

#define MODEM_APPLET_GET_PRIVATE(obj) modem_applet_get_instance_private (MODEM_APPLET (obj))
#define NETWORK_TOOL "nm-connection-editor"

typedef struct _ModemAppletPrivate ModemAppletPrivate;

struct _ModemAppletPrivate
{
  /* applet UI stuff */
  GladeXML     *xml;
  GtkIconTheme *icon_theme;
  GdkPixbuf    *icon;
  GtkWidget    *image;
  GtkTooltips  *tooltips;

  /* report window */
  GtkWidget    *report_window;
  GtkWidget    *report_window_image;
  GtkWidget    *report_window_progress;

  guint progress_id;
  guint tooltip_id;

  DialUp *dial_up;
  /* The applet asked for a connection that isn't up yet. Only such a connection shows the report window. */
  gboolean requested;
};

static void modem_applet_dispose    (GObject          *object);

static gboolean update_tooltip      (ModemApplet *applet);
static void     on_dial_up_changed  (DialUp      *dial_up,
				     ModemApplet *applet);
static void     on_dial_up_failed   (DialUp      *dial_up,
				     const gchar *reason,
				     ModemApplet *applet);

static void modem_applet_change_size (PanelApplet *applet, guint size);

static void modem_applet_change_background (PanelApplet *app,
					    PanelAppletBackgroundType type,
					    GdkColor  *colour,
					    GdkPixmap *pixmap);

static void on_modem_applet_about_clicked (BonoboUIComponent *uic,
					   ModemApplet       *applet,
					   const gchar       *verb);
static void on_modem_applet_activate      (BonoboUIComponent *uic,
					   ModemApplet       *applet,
					   const gchar       *verb);
static void on_modem_applet_deactivate    (BonoboUIComponent *uic,
					   ModemApplet       *applet,
					   const gchar       *verb);
static void on_modem_applet_properties_clicked (BonoboUIComponent *uic,
						ModemApplet       *applet,
						const gchar       *verb);
static void on_modem_applet_help_clicked  (BonoboUIComponent *uic,
					   ModemApplet       *applet,
					   const char        *verb);

static const BonoboUIVerb menu_verbs[] = {
  BONOBO_UI_UNSAFE_VERB ("Activate",   on_modem_applet_activate),
  BONOBO_UI_UNSAFE_VERB ("Deactivate", on_modem_applet_deactivate),
  BONOBO_UI_UNSAFE_VERB ("Properties", on_modem_applet_properties_clicked),
  BONOBO_UI_UNSAFE_VERB ("Help",       on_modem_applet_help_clicked),
  BONOBO_UI_UNSAFE_VERB ("About",      on_modem_applet_about_clicked),
  BONOBO_UI_VERB_END
};

G_DEFINE_TYPE_WITH_PRIVATE (ModemApplet, modem_applet, PANEL_TYPE_APPLET)

static void
modem_applet_class_init (ModemAppletClass *class)
{
  GObjectClass     *object_class;
  PanelAppletClass *applet_class;

  object_class = G_OBJECT_CLASS (class);
  applet_class = PANEL_APPLET_CLASS (class);

  object_class->dispose     = modem_applet_dispose;
  applet_class->change_size = modem_applet_change_size;
  applet_class->change_background = modem_applet_change_background;
}

static void
modem_applet_init (ModemApplet *applet)
{
  ModemAppletPrivate *priv;
  GdkPixbuf *pixbuf;

  priv = MODEM_APPLET_GET_PRIVATE (applet);

  priv->xml = glade_xml_new (GNOME_GLADEDIR "/modemlights.glade", NULL, NULL);
  priv->icon = NULL;
  priv->icon_theme = gtk_icon_theme_get_default ();
  priv->image = gtk_image_new ();
  priv->tooltips = gtk_tooltips_new ();

  priv->report_window          = glade_xml_get_widget (priv->xml, "report_window");
  priv->report_window_image    = glade_xml_get_widget (priv->xml, "report_window_image");
  priv->report_window_progress = glade_xml_get_widget (priv->xml, "report_window_progress");

  g_signal_connect (G_OBJECT (priv->report_window), "delete-event",
		    G_CALLBACK (gtk_widget_hide_on_delete), NULL);

  pixbuf = gtk_icon_theme_load_icon (priv->icon_theme, "gnome-modem", 48, 0, NULL);
  gtk_image_set_from_pixbuf (GTK_IMAGE (priv->report_window_image), pixbuf);
  if (pixbuf)
    g_object_unref (pixbuf);

  priv->tooltip_id = g_timeout_add (1000, (GSourceFunc) update_tooltip, applet);

  priv->dial_up = dial_up_new ();
  g_signal_connect (priv->dial_up, "changed",
		    G_CALLBACK (on_dial_up_changed), applet);
  g_signal_connect (priv->dial_up, "failed",
		    G_CALLBACK (on_dial_up_failed), applet);

  gtk_container_add (GTK_CONTAINER (applet), priv->image);
}

static void
modem_applet_dispose (GObject *object)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (object);

  g_clear_handle_id (&priv->progress_id, g_source_remove);
  g_clear_handle_id (&priv->tooltip_id, g_source_remove);

  if (priv->dial_up)
    {
      g_signal_handlers_disconnect_by_data (priv->dial_up, object);
      g_clear_object (&priv->dial_up);
    }

  if (priv->report_window)
    {
      gtk_widget_destroy (priv->report_window);
      priv->report_window = NULL;
    }

  g_clear_object (&priv->icon);
  g_clear_object (&priv->xml);

  G_OBJECT_CLASS (modem_applet_parent_class)->dispose (object);
}

static void
modem_applet_change_size (PanelApplet *applet,
			  guint        size)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);

  if (priv->icon)
    g_object_unref (priv->icon);

  /* this might be too much overload, maybe should we get just one icon size and scale? */
  priv->icon = gtk_icon_theme_load_icon (priv->icon_theme,
					 "gnome-modem", size, 0, NULL);
  gtk_image_set_from_pixbuf (GTK_IMAGE (priv->image), priv->icon);
}

static void
modem_applet_change_background (PanelApplet *app,
				PanelAppletBackgroundType type,
				GdkColor  *colour,
				GdkPixmap *pixmap)
{
  ModemApplet *applet = MODEM_APPLET (app);
  GtkRcStyle *rc_style;
  GtkStyle *style;

  /* reset style */
  gtk_widget_set_style (GTK_WIDGET (applet), NULL);
  rc_style = gtk_rc_style_new ();
  gtk_widget_modify_style (GTK_WIDGET (applet), rc_style);
  gtk_rc_style_unref (rc_style);

  switch (type)
    {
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

static void
show_error (ModemApplet *applet, const gchar *message, const gchar *reason)
{
  GtkWidget *dialog;

  dialog = gtk_message_dialog_new (NULL,
				   GTK_DIALOG_DESTROY_WITH_PARENT,
				   GTK_MESSAGE_ERROR,
				   GTK_BUTTONS_CLOSE,
				   "%s", message);
  gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dialog), "%s", reason);
  gtk_window_set_screen (GTK_WINDOW (dialog),
			 gtk_widget_get_screen (GTK_WIDGET (applet)));
  gtk_dialog_run (GTK_DIALOG (dialog));
  gtk_widget_destroy (dialog);
}

static gboolean
pulse_progressbar (GtkWidget *progressbar)
{
  gtk_progress_bar_pulse (GTK_PROGRESS_BAR (progressbar));
  return TRUE;
}

static void
update_popup_buttons (ModemApplet *applet)
{
  BonoboUIComponent  *component;
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);
  DialUpState         state = dial_up_get_state (priv->dial_up);

  component = panel_applet_get_popup_component (PANEL_APPLET (applet));

  bonobo_ui_component_set_prop (component,
			        "/commands/Activate",
				"sensitive", (state == DIAL_UP_DISCONNECTED) ? "1" : "0",
				NULL);
  bonobo_ui_component_set_prop (component,
			        "/commands/Deactivate",
				"sensitive", (state == DIAL_UP_CONNECTING || state == DIAL_UP_CONNECTED) ? "1" : "0",
				NULL);
}

static void
update_report_window (ModemApplet *applet)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);
  DialUpState state = dial_up_get_state (priv->dial_up);
  gboolean connecting;

  /* The request is over once the connection is up, or once it stops being set up. */
  if (state == DIAL_UP_CONNECTED || (state != DIAL_UP_CONNECTING && priv->progress_id))
    priv->requested = FALSE;
  connecting = state == DIAL_UP_CONNECTING && priv->requested;

  if (connecting && !priv->progress_id)
    {
      priv->progress_id = g_timeout_add (200, (GSourceFunc) pulse_progressbar, priv->report_window_progress);
      gtk_window_set_screen (GTK_WINDOW (priv->report_window), gtk_widget_get_screen (GTK_WIDGET (applet)));
      gtk_widget_show (priv->report_window);
    }
  else if (!connecting && priv->progress_id)
    {
      g_source_remove (priv->progress_id);
      priv->progress_id = 0;
      gtk_widget_hide (priv->report_window);
    }
}

static void
on_dial_up_changed (DialUp *dial_up, ModemApplet *applet)
{
  update_popup_buttons (applet);
  update_report_window (applet);
  update_tooltip (applet);
}

static void
on_dial_up_failed (DialUp *dial_up, const gchar *reason, ModemApplet *applet)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);

  priv->requested = FALSE;
  update_report_window (applet);
  show_error (applet, _("[!] Could not change the connection"), reason);
}

static gboolean
update_tooltip (ModemApplet *applet)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);
  gchar *text;
  gint64 t, t1, t2;

  if (dial_up_get_state (priv->dial_up) == DIAL_UP_CONNECTED)
    {
      t = dial_up_get_seconds (priv->dial_up);

      if (t < 0)
        text = g_strdup (_("Connection active, but could not get connection time"));
      else
        {
          if (t < (60 * 60 * 24))
            {
              t1 = t / 3600; /* hours */
              t2 = (t - (t1 * 3600)) / 60; /* minutes */
            }
          else
            {
              t1 = t / (3600 * 24); /* days */
              t2 = (t - (t1 * 3600 * 24)) / 3600; /* hours */
            }

          text = g_strdup_printf (_("Time connected: %.1d:%.2d"), (gint) t1, (gint) t2);
        }
    }
  else
    text = g_strdup (_("Not connected"));

  gtk_tooltips_set_tip(priv->tooltips, GTK_WIDGET (applet), text, NULL);
  g_free(text);

  return TRUE;
}

static gboolean
launch_config_tool (GdkScreen *screen, DialUp *dial_up)
{
  gchar    *argv[4], *uuid, *application;
  gboolean  ret;

  application = g_find_program_in_path (NETWORK_TOOL);

  if (!application)
    return FALSE;

  uuid = dial_up_get_uuid (dial_up);
  argv[0] = application;
  argv[1] = uuid ? g_strconcat ("--edit=", uuid, NULL) : g_strdup ("--create");
  argv[2] = uuid ? NULL : "--type=gsm";
  argv[3] = NULL;

  ret = gdk_spawn_on_screen (screen, NULL, argv, NULL, 0,
			     NULL, NULL, NULL, NULL);
  g_free (argv[1]);
  g_free (uuid);
  g_free (application);
  return ret;
}

static void
on_modem_applet_activate (BonoboUIComponent *uic,
			  ModemApplet       *applet,
			  const gchar       *verb)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);

  priv->requested = dial_up_get_state (priv->dial_up) == DIAL_UP_DISCONNECTED;
  dial_up_connect (priv->dial_up);
}

static void
on_modem_applet_deactivate (BonoboUIComponent *uic,
			    ModemApplet       *applet,
			    const gchar       *verb)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);

  priv->requested = FALSE;
  dial_up_disconnect (priv->dial_up);
  update_report_window (applet);
}

static void
on_modem_applet_properties_clicked (BonoboUIComponent *uic,
				    ModemApplet       *applet,
				    const gchar       *verb)
{
  ModemAppletPrivate *priv = MODEM_APPLET_GET_PRIVATE (applet);
  GdkScreen *screen;

  screen = gtk_widget_get_screen (GTK_WIDGET (applet));

  if (!launch_config_tool (screen, priv->dial_up))
    show_error (applet, _("Could not launch network configuration tool"),
		_("Check that it's installed in the correct path "
		  "and that it has the correct permissions"));
}

static void
on_modem_applet_about_clicked (BonoboUIComponent *uic,
			       ModemApplet       *applet,
			       const gchar       *verb)
{
  const gchar *authors[] = {
    "Carlos Garnacho Parro <carlosg@gnome.org>",
    NULL
  };
/*
  const gchar *documenters[] = {
    NULL
  };
*/
  gtk_show_about_dialog (NULL,
			 "name",               _("Modem monitor"),
			 "version",            VERSION,
			 "copyright",          "Copyright \xC2\xA9 2004 Free Software Foundation. Inc.",
			 "comments",           _("Applet for activating and monitoring a dial-up network connection."),
			 "authors",            authors,
			 /* "documenters",        documenters, */
			 "translator-credits", _("translator_credits"),
			 "logo-icon-name",     "gnome-modem",
			 NULL);
}

static void
on_modem_applet_help_clicked (BonoboUIComponent *uic,
			      ModemApplet       *applet,
			      const char        *verb)
{
  gnome_help_display_on_screen ("modemlights", NULL,
				gtk_widget_get_screen (GTK_WIDGET (applet)),
				NULL);
}

static gboolean
modem_applet_fill (ModemApplet *applet)
{
  g_return_val_if_fail (PANEL_IS_APPLET (applet), FALSE);

  gtk_widget_show_all (GTK_WIDGET (applet));

  panel_applet_setup_menu_from_file (PANEL_APPLET (applet),
				     DATADIR,
				     "GNOME_ModemLights.xml",
				     NULL,
				     menu_verbs,
				     applet);
  return TRUE;
}

static gboolean
modem_applet_factory (PanelApplet *applet,
		      const gchar *iid,
		      gpointer     data)
{
  gboolean retval = FALSE;
    
  if (!strcmp (iid, "OAFIID:GNOME_ModemLightsApplet"))
    retval = modem_applet_fill (MODEM_APPLET (applet)); 
  
  return retval;
}

PANEL_APPLET_BONOBO_FACTORY ("OAFIID:GNOME_ModemApplet_Factory",
			     TYPE_MODEM_APPLET,
			     "modem",
			     "0",
			     modem_applet_factory,
			     NULL)
