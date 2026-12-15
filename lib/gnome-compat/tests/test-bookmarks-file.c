#include <gnome-compat/bookmarks-file.h>
#include <glib/gstdio.h>

/* main points HOME and XDG_CONFIG_HOME into the test folder. */
static char *shared_path;
static char *legacy_path;

static void
remove_files (void)
{
	g_unlink (shared_path);
	g_unlink (legacy_path);
}

static void
write_file (const char *path, const char *contents)
{
	char *folder = g_path_get_dirname (path);
	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_true (g_file_set_contents (path, contents, -1, NULL));
	g_free (folder);
}

static void
assert_path (const char *expected)
{
	char *path = gnome_compat_bookmarks_get_path ();
	g_assert_cmpstr (path, ==, expected);
	g_free (path);
}

static void
test_path_prefers_shared_file (void)
{
	remove_files ();
	write_file (shared_path, "file:///shared\n");
	write_file (legacy_path, "file:///legacy\n");
	assert_path (shared_path);
}

static void
test_path_falls_back_to_legacy_file (void)
{
	remove_files ();
	assert_path (legacy_path);
}

static void
test_path_skips_shared_file_without_bookmarks (void)
{
	remove_files ();
	write_file (shared_path, "\n\xff\xfe\n\n");
	assert_path (legacy_path);
}

static void
test_read_splits_labels_and_skips_lines (void)
{
	remove_files ();
	write_file (legacy_path, "file:///a\n\nfile:///b My  label\n\xff\n" "file:///c \n");

	GList *bookmarks = gnome_compat_bookmarks_read (legacy_path);
	g_assert_cmpuint (g_list_length (bookmarks), ==, 3);
	const GnomeCompatBookmark *a = g_list_nth_data (bookmarks, 0);
	const GnomeCompatBookmark *b = g_list_nth_data (bookmarks, 1);
	const GnomeCompatBookmark *c = g_list_nth_data (bookmarks, 2);
	g_assert_cmpstr (a->uri, ==, "file:///a");
	g_assert_null (a->label);
	g_assert_cmpstr (b->uri, ==, "file:///b");
	g_assert_cmpstr (b->label, ==, "My  label");
	g_assert_cmpstr (c->uri, ==, "file:///c");
	g_assert_cmpstr (c->label, ==, "");
	g_list_free_full (bookmarks, (GDestroyNotify) gnome_compat_bookmark_free);
}

static void
test_read_missing_file (void)
{
	remove_files ();
	g_assert_null (gnome_compat_bookmarks_read (legacy_path));
}

static void
test_write_creates_folder (void)
{
	remove_files ();
	char *folder = g_path_get_dirname (shared_path);
	g_rmdir (folder);

	GList *bookmarks = g_list_append (NULL, gnome_compat_bookmark_new ("file:///a", NULL));
	bookmarks = g_list_append (bookmarks, gnome_compat_bookmark_new ("file:///b", "B"));
	g_assert_true (gnome_compat_bookmarks_write (shared_path, bookmarks, NULL));
	g_list_free_full (bookmarks, (GDestroyNotify) gnome_compat_bookmark_free);

	char *contents;
	g_assert_true (g_file_get_contents (shared_path, &contents, NULL, NULL));
	g_assert_cmpstr (contents, ==, "file:///a\nfile:///b B\n");
	g_free (contents);
	g_free (folder);
}

static void
count_change (gpointer data)
{
	gint32 *changes = data;
	(*changes)++;
}

/* Runs the main loop until the monitor reports a change, for at most five seconds. */
static void
wait_for_change (gint32 *changes)
{
	gint64 deadline = g_get_monotonic_time () + 5 * G_USEC_PER_SEC;
	while (*changes == 0 && g_get_monotonic_time () < deadline) {
		if (!g_main_context_iteration (NULL, FALSE))
			g_usleep (1000);
	}
}

static void
test_monitor_sees_both_files (void)
{
	remove_files ();
	write_file (shared_path, "");
	g_unlink (shared_path);

	gint32 changes = 0;
	GnomeCompatBookmarksMonitor *monitor = gnome_compat_bookmarks_monitor_new (count_change, &changes);

	write_file (legacy_path, "file:///legacy\n");
	wait_for_change (&changes);
	g_assert_cmpint (changes, >, 0);

	changes = 0;
	write_file (shared_path, "file:///shared\n");
	wait_for_change (&changes);
	g_assert_cmpint (changes, >, 0);

	gnome_compat_bookmarks_monitor_free (monitor);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	g_assert_nonnull (folder);
	char *home = g_build_filename (folder, "home", NULL);
	char *config = g_build_filename (folder, "config", NULL);
	g_setenv ("HOME", home, TRUE);
	g_setenv ("XDG_CONFIG_HOME", config, TRUE);
	g_assert_cmpint (g_mkdir_with_parents (home, 0700), ==, 0);
	shared_path = g_build_filename (config, "gtk-3.0", "bookmarks", NULL);
	legacy_path = g_build_filename (home, ".gtk-bookmarks", NULL);

	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/bookmarks-file/path/shared", test_path_prefers_shared_file);
	g_test_add_func ("/bookmarks-file/path/legacy", test_path_falls_back_to_legacy_file);
	g_test_add_func ("/bookmarks-file/path/shared-without-bookmarks", test_path_skips_shared_file_without_bookmarks);
	g_test_add_func ("/bookmarks-file/read/lines", test_read_splits_labels_and_skips_lines);
	g_test_add_func ("/bookmarks-file/read/missing", test_read_missing_file);
	g_test_add_func ("/bookmarks-file/write/folder", test_write_creates_folder);
	g_test_add_func ("/bookmarks-file/monitor", test_monitor_sees_both_files);
	return g_test_run ();
}
