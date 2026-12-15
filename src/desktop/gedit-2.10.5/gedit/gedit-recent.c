/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 * gedit-recent.c
 * This file is part of gedit
 *
 * Copyright (C) 2002 James Willcox
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <string.h>
#include <glib/gi18n.h>
#include <libgnomevfs/gnome-vfs-mime-utils.h>
#include <libgnomevfs/gnome-vfs-utils.h>
#include <bonobo/bonobo-ui-util.h>

#include "gedit-recent.h"
#include "gedit-file.h"
#include "gedit-prefs-manager-app.h"
#include "gedit-utils.h"

#define GEDIT_RECENT_GROUP "gedit"

typedef struct {
	BonoboUIComponent *ui_component;
	gchar             *path;
	guint              n_verbs;
	gulong             changed_id;
} GeditRecentBonobo;

static GtkRecentManager *recent_manager = NULL;
static gint recent_limit = 5;
static GList *bonobo_views = NULL;
static GList *gtk_menus = NULL;

static void update_bonobo_view (GeditRecentBonobo *view);

GtkRecentManager *
gedit_recent_get_manager (void)
{
	if (recent_manager == NULL)
		recent_manager = gtk_recent_manager_get_default ();

	return recent_manager;
}

void
gedit_recent_init (void)
{
	recent_manager = gtk_recent_manager_get_default ();
	recent_limit = gedit_prefs_manager_get_max_recents ();
}

gint
gedit_recent_get_limit (void)
{
	return recent_limit;
}

void
gedit_recent_set_limit (gint limit)
{
	GList *l;

	recent_limit = limit;

	for (l = gtk_menus; l != NULL; l = l->next) {
		gtk_recent_chooser_set_limit (GTK_RECENT_CHOOSER (l->data), limit);
	}

	for (l = bonobo_views; l != NULL; l = l->next) {
		update_bonobo_view (l->data);
	}
}

static gboolean
add_recent_file_real (gpointer data)
{
	const gchar *uri = data;
	GtkRecentData recent_data;
	const gchar *groups[] = { GEDIT_RECENT_GROUP, NULL };
	gchar *mime_type;

	mime_type = gnome_vfs_get_mime_type (uri);
	memset (&recent_data, 0, sizeof (recent_data));
	recent_data.mime_type = mime_type ? mime_type : "text/plain";
	recent_data.app_name = "gedit";
	recent_data.app_exec = "gedit %u";
	recent_data.groups = (gchar **) groups;
	recent_data.is_private = FALSE;

	gtk_recent_manager_add_full (gedit_recent_get_manager (), uri, &recent_data);
	g_free (mime_type);

	return FALSE;
}

void
gedit_recent_add (const gchar *uri)
{
	g_return_if_fail (uri != NULL);

	g_idle_add_full (G_PRIORITY_DEFAULT_IDLE,
			 add_recent_file_real,
			 g_strdup (uri),
			 g_free);
}

static gboolean
remove_recent_file_real (gpointer data)
{
	const gchar *uri = data;

	gtk_recent_manager_remove_item (gedit_recent_get_manager (), uri, NULL);

	return FALSE;
}

void
gedit_recent_remove (const gchar *uri)
{
	g_return_if_fail (uri != NULL);

	g_idle_add_full (G_PRIORITY_DEFAULT_IDLE,
			 remove_recent_file_real,
			 g_strdup (uri),
			 g_free);
}

static gboolean
is_public_gedit_item (const GtkRecentFilterInfo *filter_info, gpointer user_data)
{
	GtkRecentInfo *info;
	gboolean retval;

	info = gtk_recent_manager_lookup_item (gedit_recent_get_manager (),
					       filter_info->uri, NULL);
	if (info == NULL)
		return FALSE;

	retval = !gtk_recent_info_get_private_hint (info) &&
		 gtk_recent_info_has_group (info, GEDIT_RECENT_GROUP);
	gtk_recent_info_unref (info);

	return retval;
}

static void
recent_menu_item_activated_cb (GtkRecentChooser *chooser, gpointer user_data)
{
	GtkRecentInfo *info;

	info = gtk_recent_chooser_get_current_item (chooser);
	if (info == NULL)
		return;

	gedit_file_open_recent_uri (gtk_recent_info_get_uri (info));
	gtk_recent_info_unref (info);
}

static void
recent_menu_destroy_cb (GtkWidget *menu, gpointer user_data)
{
	gtk_menus = g_list_remove (gtk_menus, menu);
}

GtkWidget *
gedit_recent_create_menu (void)
{
	GtkWidget *menu;
	GtkRecentFilter *filter;

	filter = gtk_recent_filter_new ();
	gtk_recent_filter_add_custom (filter,
				      GTK_RECENT_FILTER_URI | GTK_RECENT_FILTER_DISPLAY_NAME,
				      is_public_gedit_item, NULL, NULL);

	menu = gtk_recent_chooser_menu_new_for_manager (gedit_recent_get_manager ());
	g_object_set (menu,
		      "filter", filter,
		      "limit", recent_limit,
		      "show-icons", TRUE,
		      "show-numbers", FALSE,
		      "show-tips", TRUE,
		      "sort-type", GTK_RECENT_SORT_MRU,
		      NULL);

	g_signal_connect (menu, "item-activated",
			  G_CALLBACK (recent_menu_item_activated_cb), NULL);
	g_signal_connect (menu, "destroy",
			  G_CALLBACK (recent_menu_destroy_cb), NULL);

	gtk_menus = g_list_prepend (gtk_menus, menu);
	return menu;
}

static gint
recent_info_compare_mru (gconstpointer a, gconstpointer b)
{
	time_t ta = gtk_recent_info_get_modified ((GtkRecentInfo *) a);
	time_t tb = gtk_recent_info_get_modified ((GtkRecentInfo *) b);

	if (ta > tb)
		return -1;
	if (ta < tb)
		return 1;
	return 0;
}

static gchar *
escape_underscores (const gchar *str)
{
	GString *out = g_string_new (NULL);
	const gchar *p;

	for (p = str; *p != '\0'; p++) {
		if (*p == '_')
			g_string_append (out, "__");
		else
			g_string_append_c (out, *p);
	}

	return g_string_free (out, FALSE);
}

static void
bonobo_recent_verb_cb (BonoboUIComponent *uic, gpointer user_data, const char *cname)
{
	const gchar *uri = user_data;

	gedit_file_open_recent_uri (uri);
}

static void
bonobo_recent_free_uri (gpointer data, GClosure *closure)
{
	g_free (data);
}

static void
clear_bonobo_view (GeditRecentBonobo *view)
{
	guint i;

	for (i = 1; i <= view->n_verbs; i++) {
		gchar *verb = g_strdup_printf ("GeditRecent%u", i);
		gchar *item_path = g_strdup_printf ("%s/%s", view->path, verb);

		bonobo_ui_component_rm (view->ui_component, item_path, NULL);
		bonobo_ui_component_remove_verb (view->ui_component, verb);

		g_free (item_path);
		g_free (verb);
	}

	view->n_verbs = 0;
}

static void
update_bonobo_view (GeditRecentBonobo *view)
{
	GList *items, *filtered = NULL, *l;
	guint count = 0;
	GString *xml;

	if (view->ui_component == NULL)
		return;

	bonobo_ui_component_freeze (view->ui_component, NULL);
	clear_bonobo_view (view);

	if (recent_limit <= 0) {
		bonobo_ui_component_thaw (view->ui_component, NULL);
		return;
	}

	items = gtk_recent_manager_get_items (gedit_recent_get_manager ());
	for (l = items; l != NULL; l = l->next) {
		GtkRecentInfo *info = l->data;

		if (!gtk_recent_info_get_private_hint (info) &&
		    gtk_recent_info_has_group (info, GEDIT_RECENT_GROUP)) {
			filtered = g_list_prepend (filtered, info);
		}
	}

	filtered = g_list_sort (filtered, recent_info_compare_mru);

	xml = g_string_new ("<placeholder name=\"Recents\" delimit=\"top\">");
	for (l = filtered; l != NULL && (gint) count < recent_limit; l = l->next) {
		GtkRecentInfo *info = l->data;
		const gchar *uri = gtk_recent_info_get_uri (info);
		const gchar *display_name = gtk_recent_info_get_display_name (info);
		gchar *uri_for_display = gtk_recent_info_get_uri_display (info);
		gchar *escaped_name = escape_underscores (display_name ? display_name : uri);
		gchar *label = g_strdup_printf ("_%u. %s", count + 1, escaped_name);
		gchar *tip = g_strdup_printf (_("Open '%s'"), uri_for_display ? uri_for_display : uri);
		gchar *escaped_label = g_markup_escape_text (label, -1);
		gchar *escaped_tip = g_markup_escape_text (tip, -1);
		gchar *verb = g_strdup_printf ("GeditRecent%u", count + 1);
		GClosure *closure;

		count++;
		g_string_append_printf (xml,
					"<menuitem name=\"%s\" verb=\"%s\" label=\"%s\" tip=\"%s\"/>",
					verb, verb, escaped_label, escaped_tip);

		closure = g_cclosure_new (G_CALLBACK (bonobo_recent_verb_cb),
					  g_strdup (uri),
					  bonobo_recent_free_uri);
		bonobo_ui_component_add_verb_full (view->ui_component, verb, closure);

		g_free (verb);
		g_free (escaped_tip);
		g_free (escaped_label);
		g_free (tip);
		g_free (label);
		g_free (escaped_name);
		g_free (uri_for_display);
	}
	g_string_append (xml, "</placeholder>");

	if (count > 0) {
		gchar *parent = g_path_get_dirname (view->path);
		bonobo_ui_component_set_translate (view->ui_component, parent, xml->str, NULL);
		g_free (parent);
	}
	view->n_verbs = count;

	g_string_free (xml, TRUE);
	g_list_free (filtered);
	g_list_free_full (items, (GDestroyNotify) gtk_recent_info_unref);

	bonobo_ui_component_thaw (view->ui_component, NULL);
}

static void
bonobo_recent_changed_cb (GtkRecentManager *manager, gpointer user_data)
{
	update_bonobo_view (user_data);
}

static void
bonobo_recent_view_free (gpointer data)
{
	GeditRecentBonobo *view = data;

	bonobo_views = g_list_remove (bonobo_views, view);
	if (view->changed_id != 0 && recent_manager != NULL) {
		g_signal_handler_disconnect (recent_manager, view->changed_id);
	}
	g_free (view->path);
	g_free (view);
}

void
gedit_recent_attach_bonobo_ui (BonoboUIComponent *ui_component,
			       const gchar       *path,
			       GObject           *owner)
{
	GeditRecentBonobo *view;

	view = g_new0 (GeditRecentBonobo, 1);
	view->ui_component = ui_component;
	view->path = g_strdup (path);
	view->changed_id = g_signal_connect (gedit_recent_get_manager (), "changed",
					     G_CALLBACK (bonobo_recent_changed_cb), view);

	bonobo_views = g_list_prepend (bonobo_views, view);
	update_bonobo_view (view);

	g_object_set_data_full (owner, "gedit-recent-bonobo-view", view, bonobo_recent_view_free);
}
