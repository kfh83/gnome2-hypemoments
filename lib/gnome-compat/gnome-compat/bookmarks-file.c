/* The file choice and the line format follow gtk/gtkfilesystem.c of GTK 2.24.33. */
#include "bookmarks-file.h"

#include <errno.h>
#include <gio/gio.h>
#include <string.h>

static char *
get_shared_path (void)
{
	return g_build_filename (g_get_user_config_dir (), "gtk-3.0", "bookmarks", NULL);
}

static char *
get_legacy_path (void)
{
	return g_build_filename (g_get_home_dir (), ".gtk-bookmarks", NULL);
}

char *
gnome_compat_bookmarks_get_path (void)
{
	char *path = get_shared_path ();
	GList *bookmarks = gnome_compat_bookmarks_read (path);
	if (bookmarks != NULL) {
		g_list_free_full (bookmarks, (GDestroyNotify) gnome_compat_bookmark_free);
		return path;
	}
	g_free (path);
	return get_legacy_path ();
}

GnomeCompatBookmark *
gnome_compat_bookmark_new (const char *uri, const char *label)
{
	g_return_val_if_fail (uri != NULL, NULL);

	GnomeCompatBookmark *bookmark = g_new (GnomeCompatBookmark, 1);
	bookmark->uri = g_strdup (uri);
	bookmark->label = g_strdup (label);
	return bookmark;
}

void
gnome_compat_bookmark_free (GnomeCompatBookmark *bookmark)
{
	if (bookmark == NULL)
		return;
	g_free (bookmark->uri);
	g_free (bookmark->label);
	g_free (bookmark);
}

GList *
gnome_compat_bookmarks_read (const char *path)
{
	g_return_val_if_fail (path != NULL, NULL);

	char *contents;
	if (!g_file_get_contents (path, &contents, NULL, NULL))
		return NULL;

	GList *bookmarks = NULL;
	char **lines = g_strsplit (contents, "\n", -1);
	for (gsize i = 0; lines[i] != NULL; i++) {
		char *line = lines[i];
		if (line[0] == '\0' || !g_utf8_validate (line, -1, NULL))
			continue;

		char *label = NULL;
		char *space = strchr (line, ' ');
		if (space != NULL) {
			*space = '\0';
			label = space + 1;
		}
		bookmarks = g_list_prepend (bookmarks, gnome_compat_bookmark_new (line, label));
	}
	g_strfreev (lines);
	g_free (contents);
	return g_list_reverse (bookmarks);
}

gboolean
gnome_compat_bookmarks_write (const char *path, GList *bookmarks, GError **error)
{
	g_return_val_if_fail (path != NULL, FALSE);

	GString *contents = g_string_new (NULL);
	for (GList *node = bookmarks; node != NULL; node = node->next) {
		const GnomeCompatBookmark *bookmark = node->data;
		g_string_append (contents, bookmark->uri);
		if (bookmark->label != NULL)
			g_string_append_printf (contents, " %s", bookmark->label);
		g_string_append_c (contents, '\n');
	}

	gboolean written = FALSE;
	char *folder = g_path_get_dirname (path);
	if (g_mkdir_with_parents (folder, 0700) != 0) {
		int saved_errno = errno;
		g_set_error (error, G_FILE_ERROR, g_file_error_from_errno (saved_errno), "[!] Can't create %s: %s",
			     folder, g_strerror (saved_errno));
	} else {
		written = g_file_set_contents (path, contents->str, (gssize) contents->len, error);
	}
	g_free (folder);
	g_string_free (contents, TRUE);
	return written;
}

struct GnomeCompatBookmarksMonitor {
	GFileMonitor *shared;
	GFileMonitor *legacy;
	void (*changed) (gpointer data);
	gpointer data;
};

static void
file_changed (GFileMonitor *file_monitor, GFile *file, GFile *other_file, GFileMonitorEvent event, gpointer user_data)
{
	GnomeCompatBookmarksMonitor *monitor = user_data;

	switch (event) {
	case G_FILE_MONITOR_EVENT_CHANGES_DONE_HINT:
	case G_FILE_MONITOR_EVENT_CREATED:
	case G_FILE_MONITOR_EVENT_DELETED:
		monitor->changed (monitor->data);
		break;
	default:
		break;
	}
}

static GFileMonitor *
watch (const char *path, GnomeCompatBookmarksMonitor *monitor)
{
	GFile *file = g_file_new_for_path (path);
	GFileMonitor *file_monitor = g_file_monitor_file (file, G_FILE_MONITOR_NONE, NULL, NULL);
	g_object_unref (file);
	if (file_monitor != NULL)
		g_signal_connect (file_monitor, "changed", G_CALLBACK (file_changed), monitor);
	return file_monitor;
}

GnomeCompatBookmarksMonitor *
gnome_compat_bookmarks_monitor_new (void (*changed) (gpointer data), gpointer data)
{
	g_return_val_if_fail (changed != NULL, NULL);

	GnomeCompatBookmarksMonitor *monitor = g_new0 (GnomeCompatBookmarksMonitor, 1);
	monitor->changed = changed;
	monitor->data = data;

	char *path = get_shared_path ();
	monitor->shared = watch (path, monitor);
	g_free (path);
	path = get_legacy_path ();
	monitor->legacy = watch (path, monitor);
	g_free (path);
	return monitor;
}

void
gnome_compat_bookmarks_monitor_free (GnomeCompatBookmarksMonitor *monitor)
{
	if (monitor == NULL)
		return;
	GFileMonitor *file_monitors[] = { monitor->shared, monitor->legacy };
	for (gsize i = 0; i < G_N_ELEMENTS (file_monitors); i++) {
		if (file_monitors[i] == NULL)
			continue;
		g_signal_handlers_disconnect_by_data (file_monitors[i], monitor);
		g_file_monitor_cancel (file_monitors[i]);
		g_object_unref (file_monitors[i]);
	}
	g_free (monitor);
}
