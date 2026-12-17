/*
 * GNOME CPUFreq Applet
 * Copyright (C) 2004 Carlos Garcia Campos <carlosgc@gnome.org>
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public
 *  License as published by the Free Software Foundation; either
 *  version 2 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public
 *  License along with this library; if not, write to the Free
 *  Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 * Authors : Carlos García Campos <carlosgc@gnome.org>
 */

#include <config.h>

#include <gnome.h>

#include "cpufreq-popup.h"
#include "cpufreq-monitor.h"

static void       cpufreq_popup_position_menu         (GtkMenu *menu, int *x, int *y,
											gboolean *push_in, gpointer  gdata);
static void       cpufreq_popup_set_frequency         (GtkWidget *widget, gpointer gdata);
static void       cpufreq_popup_menu_item_set_image   (CPUFreqApplet *applet, GtkWidget *menu_item,
											gint freq, gint max_freq);
static GtkWidget *cpufreq_popup_new                   (CPUFreqApplet *applet, GList *available_freqs);

static void
cpufreq_popup_position_menu (GtkMenu *menu, int *x, int *y,
                             gboolean *push_in, gpointer gdata)
{
	GtkWidget      *widget;
	GdkScreen      *screen;
	GdkRectangle    monitor;
	gint            monitor_num;
	GtkRequisition  requisition;
	gint            menu_xpos;
	gint            menu_ypos;

	widget = GTK_WIDGET (gdata);
	screen = gtk_widget_get_screen (widget);
	monitor_num = gdk_screen_get_monitor_at_window (screen, widget->window);
	gdk_screen_get_monitor_geometry (screen, monitor_num, &monitor);
	gtk_menu_set_monitor (menu, monitor_num);

	gtk_widget_size_request (GTK_WIDGET (menu), &requisition);

	gdk_window_get_origin (widget->window, &menu_xpos, &menu_ypos);

	menu_xpos += widget->allocation.x;
	menu_ypos += widget->allocation.y;

	switch (panel_applet_get_orient (PANEL_APPLET (widget))) {
	case PANEL_APPLET_ORIENT_DOWN:
		menu_ypos += widget->allocation.height;
		break;
	case PANEL_APPLET_ORIENT_UP:
		menu_ypos -= requisition.height;
		break;
	case PANEL_APPLET_ORIENT_RIGHT:
		menu_xpos += widget->allocation.width;
		break;
	case PANEL_APPLET_ORIENT_LEFT:
		menu_xpos -= requisition.width;
		break;
	default:
		g_assert_not_reached ();
	}

	menu_xpos = CLAMP (menu_xpos, monitor.x,
	                   MAX (monitor.x, monitor.x + monitor.width - requisition.width));
	menu_ypos = CLAMP (menu_ypos, monitor.y,
	                   MAX (monitor.y, monitor.y + monitor.height - requisition.height));

	*x = menu_xpos;
	*y = menu_ypos;
	*push_in = TRUE;
}

gboolean 
cpufreq_popup_show (CPUFreqApplet *applet, guint32 time)
{
	   GList *available_freqs = NULL;

	   if (applet->popup) {
			 gtk_widget_destroy (applet->popup);
			 applet->popup = NULL;
	   }

	   available_freqs = cpufreq_monitor_get_available_frequencies (applet->monitor);
	   if (!available_freqs)
			 return FALSE;

	   applet->popup = cpufreq_popup_new (applet, available_freqs);
			 
	   gtk_widget_grab_focus (GTK_WIDGET (applet));
			 
	   gtk_menu_popup (GTK_MENU (applet->popup), NULL, NULL,
				    cpufreq_popup_position_menu, (gpointer) applet,
				    1, time);
	   return TRUE;
}

static void
cpufreq_popup_frequency_set (GObject *source, GAsyncResult *result, gpointer gdata)
{
	   g_autoptr (GError)   error = NULL;
	   g_autoptr (GVariant) reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), result, &error);

	   if (!reply) {
			 g_dbus_error_strip_remote_error (error);
			 cpufreq_applet_display_error (_("Could not change the processor's speed"), error->message);
	   }
}

static void
cpufreq_popup_set_frequency (GtkWidget *widget, gpointer gdata)
{
	   CPUFreqApplet              *applet = CPUFREQ_APPLET (g_object_get_data (G_OBJECT (widget), "applet"));
	   g_autoptr (GError)          error = NULL;
	   g_autoptr (GDBusConnection) bus = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, &error);

	   if (!bus) {
			 cpufreq_applet_display_error (_("Could not change the processor's speed"), error->message);
			 return;
	   }

	   /* There is no time limit, because the service may ask for a password. */
	   g_dbus_connection_call (bus, "org.gnome.CPUFreqSelector", "/org/gnome/CPUFreqSelector",
						  "org.gnome.CPUFreqSelector", "SetFrequency",
						  g_variant_new ("(uu)", cpufreq_monitor_get_cpu (applet->monitor), GPOINTER_TO_UINT (gdata)),
						  NULL, G_DBUS_CALL_FLAGS_ALLOW_INTERACTIVE_AUTHORIZATION, G_MAXINT, NULL,
						  cpufreq_popup_frequency_set, NULL);
}

static void
cpufreq_popup_menu_item_set_image (CPUFreqApplet *applet, GtkWidget *menu_item,
							gint freq, gint max_freq)
{
	   gint   perc, image;
	   gchar *pixmaps[] = {
			 GNOME_PIXMAPSDIR"/cpufreq-applet/cpufreq-25.png",
			 GNOME_PIXMAPSDIR"/cpufreq-applet/cpufreq-50.png",
			 GNOME_PIXMAPSDIR"/cpufreq-applet/cpufreq-75.png",
			 GNOME_PIXMAPSDIR"/cpufreq-applet/cpufreq-100.png",
			 NULL };

	   perc = (gint) ((gint64) freq * 100 / max_freq);

	   if (perc < 30)
			 image = 0;
	   else if ((perc >= 30) && (perc < 70))
			 image = 1;
	   else if ((perc >= 70) && (perc < 90))
			 image = 2;
	   else
			 image = 3;

	   if (applet->pixbufs[image] == NULL) {
			 applet->pixbufs[image] = gdk_pixbuf_new_from_file_at_size (pixmaps[image],
															24, 24, NULL);
	   }
	   
	   gtk_image_menu_item_set_image (GTK_IMAGE_MENU_ITEM (menu_item),
							    gtk_image_new_from_pixbuf (applet->pixbufs[image]));
}

static GtkWidget *
cpufreq_popup_new (CPUFreqApplet *applet, GList *available_freqs)
{
	   GtkWidget *popup, *menu_item;
	   gchar     *label;
	   gint       freq, max_freq;

	   if (available_freqs == NULL)
			 return NULL;

	   popup = gtk_menu_new ();

	   max_freq = atoi ((gchar *) available_freqs->data); /* First item is the max freq */

	   while (available_freqs) {
			 freq = atoi ((gchar *) available_freqs->data);
			 
			 if (applet->show_mode != MODE_GRAPHIC &&
				applet->show_text_mode == MODE_TEXT_PERCENTAGE) {
				    if (freq > 0) {
						  label = g_strdup_printf ("%d%%", (gint) ((gint64) freq * 100 / max_freq));
				    } else {
						  label = g_strdup (_("Unknown"));
				    }
			 } else {
				    g_autofree gchar *text_freq = cpufreq_human_readable_freq (freq);

				    label = g_strdup_printf ("%s %s", text_freq, cpufreq_human_readable_unit (freq));
			 }
			 
			 menu_item = gtk_image_menu_item_new_with_label (label);
			 if (applet->show_mode != MODE_TEXT) {
				    cpufreq_popup_menu_item_set_image (applet, menu_item, freq, max_freq);
			 }
			 gtk_menu_shell_append (GTK_MENU_SHELL (popup), menu_item);
			 gtk_widget_show (menu_item);

			 g_object_set_data (G_OBJECT (menu_item), "applet", applet);
			 g_signal_connect (G_OBJECT (menu_item), "activate",
						    G_CALLBACK (cpufreq_popup_set_frequency),
						    GUINT_TO_POINTER (freq));

			 g_free (label);
			 
			 available_freqs = g_list_next (available_freqs);
	   }

	   return popup;
}
