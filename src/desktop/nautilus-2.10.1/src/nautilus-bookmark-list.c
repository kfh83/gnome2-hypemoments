/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */

/*
 * Nautilus
 *
 * Copyright (C) 1999, 2000 Eazel, Inc.
 *
 * Nautilus is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * Nautilus is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 * Authors: John Sullivan <sullivan@eazel.com>
 */

/* nautilus-bookmark-list.c - implementation of centralized list of bookmarks.
 */

#include <config.h>
#include "nautilus-bookmark-list.h"

#include <eel/eel-glib-extensions.h>
#include <eel/eel-gtk-macros.h>
#include <eel/eel-string.h>
#include <eel/eel-vfs-extensions.h>
#include <eel/eel-xml-extensions.h>
#include <errno.h>
#include <glib/gstdio.h>
#include <gnome-compat/bookmarks-file.h>
#include <gtk/gtksignal.h>
#include <libnautilus-private/nautilus-file-utilities.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <stdlib.h>
#include <string.h>

enum {
	CONTENTS_CHANGED,
	LAST_SIGNAL
};

/* Longer default names are shortened in the middle. */
#define MAXIMUM_NAME_LENGTH 80

static guint signals[LAST_SIGNAL];
static char *window_geometry;

/* forward declarations */
static void        destroy                              (GtkObject            *object);
static void        nautilus_bookmark_list_load_file     (NautilusBookmarkList *bookmarks);
static void        nautilus_bookmark_list_save_file     (NautilusBookmarkList *bookmarks);
static void        bookmarks_file_changed               (gpointer              data);
static void        stop_monitoring_bookmark             (NautilusBookmarkList *bookmarks,
							 NautilusBookmark     *bookmark);

/* Initialization.  */

static void
nautilus_bookmark_list_class_init (NautilusBookmarkListClass *class)
{
	GtkObjectClass *object_class;

	object_class = GTK_OBJECT_CLASS (class);

	object_class->destroy = destroy;

	signals[CONTENTS_CHANGED] =
		g_signal_new ("contents_changed",
		              G_TYPE_FROM_CLASS (object_class),
		              G_SIGNAL_RUN_LAST,
		              G_STRUCT_OFFSET (NautilusBookmarkListClass, 
						   contents_changed),
		              NULL, NULL,
		              g_cclosure_marshal_VOID__VOID,
		              G_TYPE_NONE, 0);
}

static void
nautilus_bookmark_list_init (NautilusBookmarkList *bookmarks)
{
	nautilus_bookmark_list_load_file (bookmarks);
	bookmarks->monitor = gnome_compat_bookmarks_monitor_new (bookmarks_file_changed, bookmarks);
}

EEL_CLASS_BOILERPLATE (NautilusBookmarkList, nautilus_bookmark_list, GTK_TYPE_OBJECT)

static void
stop_monitoring_one (gpointer data, gpointer user_data)
{
	g_assert (NAUTILUS_IS_BOOKMARK (data));
	g_assert (NAUTILUS_IS_BOOKMARK_LIST (user_data));

	stop_monitoring_bookmark (NAUTILUS_BOOKMARK_LIST (user_data), 
				  NAUTILUS_BOOKMARK (data));
}		  

static void
clear (NautilusBookmarkList *bookmarks)
{
	g_list_foreach (bookmarks->list, stop_monitoring_one, bookmarks);
	eel_g_object_list_free (bookmarks->list);
	bookmarks->list = NULL;
}

static void
destroy (GtkObject *object)
{
	NautilusBookmarkList *bookmarks = NAUTILUS_BOOKMARK_LIST (object);

	gnome_compat_bookmarks_monitor_free (bookmarks->monitor);
	bookmarks->monitor = NULL;
	clear (bookmarks);
	g_free (bookmarks->file_path);
	bookmarks->file_path = NULL;
}

static void
bookmark_in_list_changed_callback (NautilusBookmark *bookmark,
				   NautilusBookmarkList *bookmarks)
{
	g_assert (NAUTILUS_IS_BOOKMARK (bookmark));
	g_assert (NAUTILUS_IS_BOOKMARK_LIST (bookmarks));

	/* A new name or location is saved. */
	nautilus_bookmark_list_contents_changed (bookmarks);
}				   
				   
static void
stop_monitoring_bookmark (NautilusBookmarkList *bookmarks,
			  NautilusBookmark *bookmark)
{
	g_signal_handlers_disconnect_by_func (bookmark,
					      bookmark_in_list_changed_callback,
					      bookmarks);
}

static void
insert_bookmark_internal (NautilusBookmarkList *bookmarks,
			  NautilusBookmark *bookmark,
			  int index)
{
	bookmarks->list = g_list_insert (bookmarks->list, bookmark, index);

	g_signal_connect_object (bookmark, "appearance_changed",
				 G_CALLBACK (bookmark_in_list_changed_callback), bookmarks, 0);
	g_signal_connect_object (bookmark, "contents_changed",
				 G_CALLBACK (bookmark_in_list_changed_callback), bookmarks, 0);
}

/**
 * nautilus_bookmark_list_append:
 *
 * Append a bookmark to a bookmark list.
 * @bookmarks: NautilusBookmarkList to append to.
 * @bookmark: Bookmark to append a copy of.
 **/
void
nautilus_bookmark_list_append (NautilusBookmarkList *bookmarks, 
			       NautilusBookmark *bookmark)
{
	g_return_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks));
	g_return_if_fail (NAUTILUS_IS_BOOKMARK (bookmark));

	insert_bookmark_internal (bookmarks, 
				  nautilus_bookmark_copy (bookmark), 
				  -1);

	nautilus_bookmark_list_contents_changed (bookmarks);
}

/**
 * nautilus_bookmark_list_contains:
 *
 * Check whether a bookmark with matching name and url is already in the list.
 * @bookmarks: NautilusBookmarkList to check contents of.
 * @bookmark: NautilusBookmark to match against.
 * 
 * Return value: TRUE if matching bookmark is in list, FALSE otherwise
 **/
gboolean
nautilus_bookmark_list_contains (NautilusBookmarkList *bookmarks, 
				 NautilusBookmark *bookmark)
{
	g_return_val_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks), FALSE);
	g_return_val_if_fail (NAUTILUS_IS_BOOKMARK (bookmark), FALSE);

	return g_list_find_custom (bookmarks->list, 
				   (gpointer)bookmark, 
				   nautilus_bookmark_compare_with) 
		!= NULL;
}

/**
 * nautilus_bookmark_list_contents_changed:
 * 
 * Save the bookmark list to disk, and emit the contents_changed signal.
 * @bookmarks: NautilusBookmarkList whose contents have been modified.
 **/ 
void
nautilus_bookmark_list_contents_changed (NautilusBookmarkList *bookmarks)
{
	g_return_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks));

	nautilus_bookmark_list_save_file (bookmarks);
	g_signal_emit (bookmarks, 
			 signals[CONTENTS_CHANGED], 0);
}


/**
 * nautilus_bookmark_list_delete_item_at:
 * 
 * Delete the bookmark at the specified position.
 * @bookmarks: the list of bookmarks.
 * @index: index, must be less than length of list.
 **/
void			
nautilus_bookmark_list_delete_item_at (NautilusBookmarkList *bookmarks, 
				      guint index)
{
	GList *doomed;

	g_return_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks));
	g_return_if_fail (index < g_list_length (bookmarks->list));

	doomed = g_list_nth (bookmarks->list, index);
	bookmarks->list = g_list_remove_link (bookmarks->list, doomed);

	g_assert (NAUTILUS_IS_BOOKMARK (doomed->data));
	stop_monitoring_bookmark (bookmarks, NAUTILUS_BOOKMARK (doomed->data));
	g_object_unref (doomed->data);
	
	g_list_free_1 (doomed);
	
	nautilus_bookmark_list_contents_changed (bookmarks);
}

/**
 * nautilus_bookmark_list_delete_items_with_uri:
 * 
 * Delete all bookmarks with the given uri.
 * @bookmarks: the list of bookmarks.
 * @uri: The uri to match.
 **/
void			
nautilus_bookmark_list_delete_items_with_uri (NautilusBookmarkList *bookmarks, 
				      	      const char *uri)
{
	GList *node, *next;
	gboolean list_changed;
	char *bookmark_uri;

	g_return_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks));
	g_return_if_fail (uri != NULL);

	list_changed = FALSE;
	for (node = bookmarks->list; node != NULL;  node = next) {
		next = node->next;

		bookmark_uri = nautilus_bookmark_get_uri (NAUTILUS_BOOKMARK (node->data));
		if (eel_strcmp (bookmark_uri, uri) == 0) {
			bookmarks->list = g_list_remove_link (bookmarks->list, node);
			stop_monitoring_bookmark (bookmarks, NAUTILUS_BOOKMARK (node->data));
			g_object_unref (node->data);
			g_list_free_1 (node);
			list_changed = TRUE;
		}
		g_free (bookmark_uri);
	}

	if (list_changed) {
		nautilus_bookmark_list_contents_changed (bookmarks);
	}
}

/**
 * nautilus_bookmark_list_get_window_geometry:
 * 
 * Get a string representing the bookmark_list's window's geometry.
 * This is the value set earlier by nautilus_bookmark_list_set_window_geometry.
 * @bookmarks: the list of bookmarks associated with the window.
 * Return value: string representation of window's geometry, suitable for
 * passing to gnome_parse_geometry(), or NULL if
 * no window geometry has yet been saved for this bookmark list.
 **/
const char *
nautilus_bookmark_list_get_window_geometry (NautilusBookmarkList *bookmarks)
{
	return window_geometry;
}

/**
 * nautilus_bookmark_list_insert_item:
 * 
 * Insert a bookmark at a specified position.
 * @bookmarks: the list of bookmarks.
 * @index: the position to insert the bookmark at.
 * @new_bookmark: the bookmark to insert a copy of.
 **/
void			
nautilus_bookmark_list_insert_item (NautilusBookmarkList *bookmarks,
				    NautilusBookmark* new_bookmark,
				    guint index)
{
	g_return_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks));
	g_return_if_fail (index <= g_list_length (bookmarks->list));

	insert_bookmark_internal (bookmarks, 
				  nautilus_bookmark_copy (new_bookmark), 
				  index);

	nautilus_bookmark_list_contents_changed (bookmarks);
}

/**
 * nautilus_bookmark_list_item_at:
 * 
 * Get the bookmark at the specified position.
 * @bookmarks: the list of bookmarks.
 * @index: index, must be less than length of list.
 * 
 * Return value: the bookmark at position @index in @bookmarks.
 **/
NautilusBookmark *
nautilus_bookmark_list_item_at (NautilusBookmarkList *bookmarks, guint index)
{
	g_return_val_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks), NULL);
	g_return_val_if_fail (index < g_list_length (bookmarks->list), NULL);

	return NAUTILUS_BOOKMARK (g_list_nth_data (bookmarks->list, index));
}

/**
 * nautilus_bookmark_list_length:
 * 
 * Get the number of bookmarks in the list.
 * @bookmarks: the list of bookmarks.
 * 
 * Return value: the length of the bookmark list.
 **/
guint
nautilus_bookmark_list_length (NautilusBookmarkList *bookmarks)
{
	g_return_val_if_fail (NAUTILUS_IS_BOOKMARK_LIST(bookmarks), 0);

	return g_list_length (bookmarks->list);
}

/* The name Nautilus gives a bookmark that has no label of its own. */
static char *
get_default_name (const char *uri)
{
	char *title, *name;

	title = nautilus_compute_title_for_uri (uri);
	name = eel_str_middle_truncate (title, MAXIMUM_NAME_LENGTH);
	g_free (title);
	return name;
}

/* The label the file holds for a bookmark: none when its name is the default one. */
static char *
get_label (const char *uri, const char *name)
{
	char *default_name;
	gboolean is_default;

	default_name = get_default_name (uri);
	is_default = eel_strcmp (name, default_name) == 0;
	g_free (default_name);
	return is_default ? NULL : g_strdup (name);
}

static GList *
get_file_entries (NautilusBookmarkList *bookmarks)
{
	GList *entries, *node;
	char *uri, *name, *label;

	entries = NULL;
	for (node = bookmarks->list; node != NULL; node = node->next) {
		uri = nautilus_bookmark_get_uri (NAUTILUS_BOOKMARK (node->data));
		name = nautilus_bookmark_get_name (NAUTILUS_BOOKMARK (node->data));
		label = get_label (uri, name);
		entries = g_list_prepend (entries, gnome_compat_bookmark_new (uri, label));
		g_free (uri);
		g_free (name);
		g_free (label);
	}
	return g_list_reverse (entries);
}

static gboolean
entries_equal (GList *a, GList *b)
{
	const GnomeCompatBookmark *entry_a, *entry_b;

	for (; a != NULL && b != NULL; a = a->next, b = b->next) {
		entry_a = a->data;
		entry_b = b->data;
		if (strcmp (entry_a->uri, entry_b->uri) != 0 || eel_strcmp (entry_a->label, entry_b->label) != 0) {
			return FALSE;
		}
	}
	return a == NULL && b == NULL;
}

/* Whether the file Nautilus would read now holds the bookmarks in memory. */
static gboolean
file_holds_list (NautilusBookmarkList *bookmarks)
{
	char *path;
	GList *file_entries, *list_entries;
	gboolean holds;

	path = gnome_compat_bookmarks_get_path ();
	file_entries = gnome_compat_bookmarks_read (path);
	list_entries = get_file_entries (bookmarks);
	holds = eel_strcmp (path, bookmarks->file_path) == 0 && entries_equal (file_entries, list_entries);
	g_list_free_full (file_entries, (GDestroyNotify) gnome_compat_bookmark_free);
	g_list_free_full (list_entries, (GDestroyNotify) gnome_compat_bookmark_free);
	g_free (path);
	return holds;
}

/* Moves the bookmarks of the file Nautilus kept before it shared GTK's into the shared file, once. Bookmarks for a
 * location the shared file already holds are left out, and the old file is renamed so it isn't read again. */
static void
import_nautilus_bookmarks (void)
{
	char *user_directory, *old_path, *imported_path, *path;
	xmlDocPtr doc;
	xmlNodePtr node;
	xmlChar *uri, *name;
	GList *entries, *entry;
	char *label;
	gboolean known;
	GError *error;

	user_directory = nautilus_get_user_directory ();
	old_path = g_build_filename (user_directory, "bookmarks.xml", NULL);
	g_free (user_directory);
	if (!g_file_test (old_path, G_FILE_TEST_EXISTS)) {
		g_free (old_path);
		return;
	}

	path = gnome_compat_bookmarks_get_path ();
	entries = gnome_compat_bookmarks_read (path);
	doc = xmlParseFile (old_path);
	for (node = eel_xml_get_root_children (doc); node != NULL; node = node->next) {
		if (node->type != XML_ELEMENT_NODE || strcmp ((const char *) node->name, "bookmark") != 0) {
			continue;
		}
		uri = xmlGetProp (node, BAD_CAST "uri");
		if (uri == NULL) {
			continue;
		}
		known = FALSE;
		for (entry = entries; entry != NULL && !known; entry = entry->next) {
			known = eel_uris_match (((GnomeCompatBookmark *) entry->data)->uri, (const char *) uri);
		}
		if (!known) {
			name = eel_xml_get_property_translated (node, "name");
			label = get_label ((const char *) uri, (const char *) name);
			entries = g_list_append (entries, gnome_compat_bookmark_new ((const char *) uri, label));
			g_free (label);
			xmlFree (name);
		}
		xmlFree (uri);
	}
	if (doc != NULL) {
		xmlFreeDoc (doc);
	}

	error = NULL;
	if (gnome_compat_bookmarks_write (path, entries, &error)) {
		imported_path = g_strconcat (old_path, ".imported", NULL);
		if (g_rename (old_path, imported_path) != 0) {
			g_warning ("[!] Can't rename %s to %s: %s", old_path, imported_path, g_strerror (errno));
		}
		g_free (imported_path);
	} else {
		g_warning ("[!] Can't bring the bookmarks of %s over to %s: %s", old_path, path, error->message);
		g_error_free (error);
	}
	g_list_free_full (entries, (GDestroyNotify) gnome_compat_bookmark_free);
	g_free (path);
	g_free (old_path);
}

/**
 * nautilus_bookmark_list_load_file:
 * 
 * Reads bookmarks from file, clobbering contents in memory.
 * @bookmarks: the list of bookmarks to fill with file contents.
 **/
static void
nautilus_bookmark_list_load_file (NautilusBookmarkList *bookmarks)
{
	GList *entries, *node;
	const GnomeCompatBookmark *entry;
	char *default_name;

	/* Wipe out old list. */
	clear (bookmarks);

	import_nautilus_bookmarks ();

	g_free (bookmarks->file_path);
	bookmarks->file_path = gnome_compat_bookmarks_get_path ();
	entries = gnome_compat_bookmarks_read (bookmarks->file_path);
	for (node = entries; node != NULL; node = node->next) {
		entry = node->data;
		if (entry->label != NULL) {
			insert_bookmark_internal (bookmarks, nautilus_bookmark_new (entry->uri, entry->label), -1);
		} else {
			default_name = get_default_name (entry->uri);
			insert_bookmark_internal (bookmarks, nautilus_bookmark_new (entry->uri, default_name), -1);
			g_free (default_name);
		}
	}
	g_list_free_full (entries, (GDestroyNotify) gnome_compat_bookmark_free);
}

/* Another program, or another Nautilus, changed a bookmark file. */
static void
bookmarks_file_changed (gpointer data)
{
	NautilusBookmarkList *bookmarks = NAUTILUS_BOOKMARK_LIST (data);

	if (file_holds_list (bookmarks)) {
		return;
	}
	nautilus_bookmark_list_load_file (bookmarks);
	g_signal_emit (bookmarks, signals[CONTENTS_CHANGED], 0);
}

/**
 * nautilus_bookmark_list_new:
 * 
 * Create a new bookmark_list, with contents read from disk.
 * 
 * Return value: A pointer to the new widget.
 **/
NautilusBookmarkList *
nautilus_bookmark_list_new (void)
{
	NautilusBookmarkList *list;

	list = NAUTILUS_BOOKMARK_LIST (g_object_new (NAUTILUS_TYPE_BOOKMARK_LIST, NULL));
	g_object_ref (list);
	gtk_object_sink (GTK_OBJECT (list));

	return list;
}

/**
 * nautilus_bookmark_list_save_file:
 * 
 * Save bookmarks to disk.
 * @bookmarks: the list of bookmarks to save.
 **/
static void
nautilus_bookmark_list_save_file (NautilusBookmarkList *bookmarks)
{
	GList *entries;
	GError *error;

	/* A loaded icon changes nothing the file holds. */
	if (file_holds_list (bookmarks)) {
		return;
	}

	entries = get_file_entries (bookmarks);
	error = NULL;
	if (!gnome_compat_bookmarks_write (bookmarks->file_path, entries, &error)) {
		g_warning ("[!] Can't save the bookmarks: %s", error->message);
		g_error_free (error);
	}
	g_list_free_full (entries, (GDestroyNotify) gnome_compat_bookmark_free);
}

/**
 * nautilus_bookmark_list_set_window_geometry:
 * 
 * Set a bookmarks window's geometry (position & size), in string form. It is
 * kept for the rest of the session.
 * @bookmarks: the list of bookmarks associated with the window.
 * @geometry: the new window geometry string.
 **/
void
nautilus_bookmark_list_set_window_geometry (NautilusBookmarkList *bookmarks,
					    const char *geometry)
{
	g_return_if_fail (NAUTILUS_IS_BOOKMARK_LIST (bookmarks));
	g_return_if_fail (geometry != NULL);

	g_free (window_geometry);
	window_geometry = g_strdup (geometry);
}
