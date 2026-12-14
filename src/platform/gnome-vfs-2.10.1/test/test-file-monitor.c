/* File and folder monitors report what happens to files. */
#include <string.h>
#include <glib/gstdio.h>
#include <libgnomevfs/gnome-vfs.h>

typedef struct {
	GnomeVFSMonitorEventType type;
	const char *name; /* "" for the monitored file itself */
	gboolean is_seen;
} Expected;

static char *folder;

static void
monitor_event (GnomeVFSMonitorHandle *handle, const char *monitor_uri, const char *info_uri,
	       GnomeVFSMonitorEventType type, gpointer data)
{
	Expected *expected = data;
	const char *name = g_str_has_prefix (info_uri, monitor_uri) ? info_uri + strlen (monitor_uri) : info_uri;

	if (type == expected->type && strcmp (name, expected->name) == 0)
		expected->is_seen = TRUE;
}

static void
wait_for (Expected *expected, GnomeVFSMonitorEventType type, const char *name)
{
	gint64 end = g_get_monotonic_time () + 10 * G_USEC_PER_SEC;

	expected->type = type;
	expected->name = name;
	while (!expected->is_seen) {
		g_main_context_iteration (NULL, FALSE);
		g_usleep (1000);
		if (g_get_monotonic_time () > end)
			g_error ("No event %d for '%s'", type, name);
	}
	expected->is_seen = FALSE;
}

static GnomeVFSMonitorHandle *
add_monitor (const char *path, GnomeVFSMonitorType type, Expected *expected)
{
	GnomeVFSMonitorHandle *handle;
	char *uri = gnome_vfs_get_uri_from_local_path (path);

	g_assert_cmpint (gnome_vfs_monitor_add (&handle, uri, type, monitor_event, expected), ==, GNOME_VFS_OK);
	g_free (uri);
	return handle;
}

static void
write_file (const char *path, const char *text)
{
	g_assert_true (g_file_set_contents_full (path, text, -1, G_FILE_SET_CONTENTS_NONE, 0644, NULL));
}

static void
test_folder (void)
{
	Expected expected = { 0, "", FALSE };
	GnomeVFSMonitorHandle *handle = add_monitor (folder, GNOME_VFS_MONITOR_DIRECTORY, &expected);
	char *path = g_build_filename (folder, "a b", NULL);
	char *new_path = g_build_filename (folder, "c", NULL);

	write_file (path, "1");
	wait_for (&expected, GNOME_VFS_MONITOR_EVENT_CREATED, "/a%20b");
	write_file (path, "2");
	wait_for (&expected, GNOME_VFS_MONITOR_EVENT_CHANGED, "/a%20b");
	g_assert_cmpint (g_rename (path, new_path), ==, 0);
	wait_for (&expected, GNOME_VFS_MONITOR_EVENT_CREATED, "/c");
	g_assert_cmpint (g_remove (new_path), ==, 0);
	wait_for (&expected, GNOME_VFS_MONITOR_EVENT_DELETED, "/c");

	gnome_vfs_monitor_cancel (handle);
	g_free (path);
	g_free (new_path);
}

static void
test_file (void)
{
	Expected expected = { 0, "", FALSE };
	char *path = g_build_filename (folder, "file", NULL);
	/* The file doesn't exist yet. */
	GnomeVFSMonitorHandle *handle = add_monitor (path, GNOME_VFS_MONITOR_FILE, &expected);

	write_file (path, "1");
	wait_for (&expected, GNOME_VFS_MONITOR_EVENT_CREATED, "");
	g_assert_cmpint (g_chmod (path, 0600), ==, 0);
	wait_for (&expected, GNOME_VFS_MONITOR_EVENT_CHANGED, "");
	g_assert_cmpint (g_remove (path), ==, 0);
	wait_for (&expected, GNOME_VFS_MONITOR_EVENT_DELETED, "");

	gnome_vfs_monitor_cancel (handle);
	g_free (path);
}

static gpointer
add_and_cancel (gpointer data)
{
	Expected expected = { 0, "", FALSE };
	int i;

	for (i = 0; i < 300; i++)
		gnome_vfs_monitor_cancel (add_monitor (folder, GNOME_VFS_MONITOR_DIRECTORY, &expected));
	g_atomic_int_set ((gint *) data, TRUE);
	return NULL;
}

/* Events that arrive while another thread cancels are dropped. */
static void
test_cancel_in_thread (void)
{
	gint is_done = FALSE;
	char *path = g_build_filename (folder, "busy", NULL);
	GThread *thread = g_thread_new ("cancel", add_and_cancel, &is_done);

	while (!g_atomic_int_get (&is_done)) {
		write_file (path, "1");
		g_main_context_iteration (NULL, FALSE);
	}
	g_thread_join (thread);
	while (g_main_context_iteration (NULL, FALSE));
	g_assert_cmpint (g_remove (path), ==, 0);
	g_free (path);
}

int
main (void)
{
	g_assert_true (gnome_vfs_init ());
	folder = g_dir_make_tmp ("monitor-XXXXXX", NULL);

	test_folder ();
	test_file ();
	test_cancel_in_thread ();

	g_assert_cmpint (g_rmdir (folder), ==, 0);
	g_free (folder);
	gnome_vfs_shutdown ();
	return 0;
}
