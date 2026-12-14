/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 * panel-recent.c
 *
 * Copyright (C) 2002 James Willcox <jwillcox@gnome.org>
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
 *
 * Authors:
 * 	James Willcox <jwillcox@gnome.org>
 */

#include <config.h>

#include <string.h>
#include <glib/gi18n.h>
#include <libgnomevfs/gnome-vfs-mime-handlers.h>
#include <libgnomevfs/gnome-vfs-utils.h>
#include "menu.h"
#include "panel-gconf.h"
#include "panel-util.h"
#include "panel-globals.h"
#include "panel-recent.h"
#include "panel-stock-icons.h"
#include "panel-multiscreen.h"

/* The number of documents in the menu, for which 0 stands for the default */
#define RECENT_LIMIT_KEY     "/desktop/gnome/recent_files/default_limit"
#define RECENT_LIMIT_DEFAULT 10

static gboolean
show_uri (const char *uri, const char *mime_type, GdkScreen *screen,
	  GError **error)
{
	char **env;
	GnomeVFSResult result;
	GnomeVFSMimeApplication *app;
	GList *uris = NULL;

	app = gnome_vfs_mime_get_default_application_for_uri (uri, mime_type);
	if (app == NULL) {
		g_set_error (error, 0, 0, _("Couldn't find a suitable application"));
		return FALSE;
	}

	env = panel_make_environment_for_screen (screen, NULL);

	uris = g_list_append (uris, (gpointer)uri);
	result = gnome_vfs_mime_application_launch_with_env (app, uris, env);
	g_list_free (uris);

	g_strfreev (env);
	gnome_vfs_mime_application_free (app);

	if (result != GNOME_VFS_OK) {
		return FALSE;
	}

	return TRUE;
}


static void
recent_documents_activate_cb (GtkRecentChooser *chooser,
			      gpointer          dummy)
{
	GtkRecentInfo *info;
	GdkScreen     *screen;
	const char    *uri;
	GError        *error = NULL;

	info = gtk_recent_chooser_get_current_item (chooser);
	if (!info)
		return;

	screen = gtk_widget_get_screen (GTK_WIDGET (chooser));
	uri = gtk_recent_info_get_uri (info);

	if (!show_uri (uri, gtk_recent_info_get_mime_type (info), screen, &error)) {
		if (error != NULL) {
			panel_error_dialog (screen,
					    "cannot_open_recent_doc", TRUE,
					    _("Cannot open recently used document"),
					    "%s",
					    error->message);
			g_error_free (error);
		} else {
			char *display_uri;

			display_uri = gtk_recent_info_get_uri_display (info);
			panel_error_dialog (screen,
					    "cannot_open_recent_doc_unknown",
					    TRUE,
					    _("Cannot open recently used document"),
					    _("An unknown error occurred while trying to open %s"),
					    display_uri ? display_uri : uri);
			g_free (display_uri);
		}
	}

	gtk_recent_info_unref (info);
}

static gboolean
is_public (const GtkRecentFilterInfo *filter_info,
	   gpointer                   dummy)
{
	GtkRecentInfo *info;
	gboolean       retval;

	info = gtk_recent_manager_lookup_item (gtk_recent_manager_get_default (),
					       filter_info->uri, NULL);
	if (!info)
		return FALSE;

	retval = !gtk_recent_info_get_private_hint (info);
	gtk_recent_info_unref (info);

	return retval;
}

/* The menu leaves out private documents, so they don't count. */
static void
update_sensitivity (GtkRecentManager *manager,
		    GtkWidget        *menu_item)
{
	GList    *items, *l;
	gboolean  found = FALSE;

	items = gtk_recent_manager_get_items (manager);
	for (l = items; l && !found; l = l->next)
		found = !gtk_recent_info_get_private_hint (l->data);
	g_list_free_full (items, (GDestroyNotify) gtk_recent_info_unref);

	gtk_widget_set_sensitive (menu_item, found);
}

static GtkWidget *clear_recent_dialog = NULL;

static void
clear_dialog_response (GtkWidget *widget,
		       int        response,
		       gpointer   dummy)
{
        if (response == GTK_RESPONSE_ACCEPT)
		gtk_recent_manager_purge_items (gtk_recent_manager_get_default (), NULL);

	gtk_widget_destroy (widget);
}

static void
recent_documents_clear_cb (GtkMenuItem *menuitem,
			   gpointer     dummy)
{
	gpointer tmp;

	if (clear_recent_dialog != NULL) {
		gtk_window_set_screen (GTK_WINDOW (clear_recent_dialog),
				       gtk_widget_get_screen (GTK_WIDGET (menuitem)));
		gtk_window_present (GTK_WINDOW (clear_recent_dialog));
		return;
	}

	clear_recent_dialog = gtk_message_dialog_new (NULL,
						      0 /* flags */,
						      GTK_MESSAGE_QUESTION,
						      GTK_BUTTONS_NONE,
						      _("Clear the Recent Documents list?"));
	gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (clear_recent_dialog),
						  _("If you clear the Recent Documents list, you clear the following:\n\n"
						    "\342\200\242 All items from the Places \342\206\222 Recent Documents menu item.\n"
						    "\342\200\242 All items from the recent documents list in all applications."));

	gtk_dialog_add_buttons (GTK_DIALOG (clear_recent_dialog),
				GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
				PANEL_STOCK_CLEAR, GTK_RESPONSE_ACCEPT,
				NULL);

	gtk_container_set_border_width (GTK_CONTAINER (clear_recent_dialog), 6);

	gtk_dialog_set_default_response (GTK_DIALOG (clear_recent_dialog), GTK_RESPONSE_ACCEPT);

	g_signal_connect (clear_recent_dialog, "response",
			  G_CALLBACK (clear_dialog_response), NULL);

	tmp = &clear_recent_dialog;
	g_object_add_weak_pointer (G_OBJECT (clear_recent_dialog), tmp);

	gtk_window_set_screen (GTK_WINDOW (clear_recent_dialog),
			       gtk_widget_get_screen (GTK_WIDGET (menuitem)));
	gtk_widget_show (clear_recent_dialog);
}

static GtkWidget *
create_recent_menu (void)
{
	GtkWidget       *menu;
	GtkRecentFilter *filter;
	int              limit;

	limit = gconf_client_get_int (panel_gconf_get_client (),
				      RECENT_LIMIT_KEY, NULL);

	/* GTK's menu doesn't leave out private documents by itself.
	 * GTK 2.24 only passes the URI when the display name is wanted too. */
	filter = gtk_recent_filter_new ();
	gtk_recent_filter_add_custom (filter,
				      GTK_RECENT_FILTER_URI | GTK_RECENT_FILTER_DISPLAY_NAME,
				      is_public, NULL, NULL);

	menu = gtk_recent_chooser_menu_new_for_manager (gtk_recent_manager_get_default ());
	g_object_set (menu,
		      "filter", filter,
		      "limit", limit > 0 ? limit : RECENT_LIMIT_DEFAULT,
		      "show-tips", TRUE,
		      "sort-type", GTK_RECENT_SORT_MRU,
		      NULL);

	g_signal_connect (menu, "item_activated",
			  G_CALLBACK (recent_documents_activate_cb), NULL);
	g_signal_connect (menu, "button_press_event",
			  G_CALLBACK (menu_dummy_button_press_event), NULL);

	return menu;
}

void
panel_recent_append_documents_menu (GtkWidget *top_menu)
{
	GtkRecentManager *manager;
	GtkWidget        *menu;
	GtkWidget        *menu_item;

	manager = gtk_recent_manager_get_default ();

	menu_item = gtk_image_menu_item_new ();
	setup_menu_item_with_icon (menu_item,
				   panel_menu_icon_get_size (),
				   NULL,
				   GTK_STOCK_OPEN,
				   _("Recent Documents"),
				   TRUE);
	menu = create_recent_menu ();
	gtk_menu_item_set_submenu (GTK_MENU_ITEM (menu_item), menu);

	gtk_menu_shell_append (GTK_MENU_SHELL (top_menu), menu_item);
	gtk_widget_show_all (menu_item);

	g_signal_connect_object (manager, "changed",
				 G_CALLBACK (update_sensitivity),
				 menu_item, 0);
	update_sensitivity (manager, menu_item);

	add_menu_separator (menu);

	menu_item = gtk_image_menu_item_new ();
	setup_menu_item_with_icon (menu_item,
				   panel_menu_icon_get_size (),
				   NULL,
				   GTK_STOCK_CLEAR,
				   _("Clear Recent Documents"),
				   TRUE);
	gtk_tooltips_set_tip (panel_tooltips,
			      menu_item,
			      _("Clear all items from the recent documents list"),
			      NULL);
	gtk_menu_shell_append (GTK_MENU_SHELL (menu), menu_item);

	g_signal_connect (menu_item, "activate",
			  G_CALLBACK (recent_documents_clear_cb), NULL);
}
