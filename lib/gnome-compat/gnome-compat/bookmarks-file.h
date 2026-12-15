/* The bookmark file that GTK's file chooser shares with other programs. */
#ifndef GNOME_COMPAT_BOOKMARKS_FILE_H
#define GNOME_COMPAT_BOOKMARKS_FILE_H

#include <glib.h>

G_BEGIN_DECLS

typedef struct {
	char *uri;
	char *label; /* NULL when the bookmark has none */
} GnomeCompatBookmark;

/* The file the system's GTK file chooser uses: $XDG_CONFIG_HOME/gtk-3.0/bookmarks when it holds a bookmark, and
 * ~/.gtk-bookmarks otherwise. Write changes back to the file they were read from, as GTK does. */
char *gnome_compat_bookmarks_get_path (void);

/* The bookmarks in the file, in order, or NULL when it can't be read or holds none. Each line holds a URI and an
 * optional label after the first space. Empty lines and lines that aren't UTF-8 are skipped, as GTK does. */
GList *gnome_compat_bookmarks_read (const char *path);

/* Replaces the file with the bookmarks, creating its folder when needed. */
gboolean gnome_compat_bookmarks_write (const char *path, GList *bookmarks, GError **error);

GnomeCompatBookmark *gnome_compat_bookmark_new (const char *uri, const char *label);
void gnome_compat_bookmark_free (GnomeCompatBookmark *bookmark);

/* Calls changed when either bookmark file is created, changed or deleted, so a program can read the bookmarks again
 * from the path gnome_compat_bookmarks_get_path gives then. */
typedef struct GnomeCompatBookmarksMonitor GnomeCompatBookmarksMonitor;
GnomeCompatBookmarksMonitor *gnome_compat_bookmarks_monitor_new (void (*changed) (gpointer data), gpointer data);
void gnome_compat_bookmarks_monitor_free (GnomeCompatBookmarksMonitor *monitor);

G_END_DECLS

#endif
