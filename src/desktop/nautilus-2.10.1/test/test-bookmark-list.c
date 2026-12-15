#include <config.h>
#include "nautilus-bookmark-list.h"
#include <bonobo/bonobo-main.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <libgnomevfs/gnome-vfs-init.h>
#include <libnautilus-private/nautilus-directory-metafile.h>
#include <libnautilus-private/nautilus-file-utilities.h>
#include <libnautilus-private/nautilus-global-preferences.h>

/* The test runs in a private home, so these are the files of the shared bookmark rule. */
static char *shared_path;
static char *legacy_path;
static char *old_path;
static char *home_uri;

static void
write_file (const char *path, const char *contents)
{
	char *folder = g_path_get_dirname (path);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_true (g_file_set_contents (path, contents, -1, NULL));
	g_free (folder);
}

static void
assert_file (const char *path, const char *expected)
{
	char *contents;

	g_assert_true (g_file_get_contents (path, &contents, NULL, NULL));
	g_assert_cmpstr (contents, ==, expected);
	g_free (contents);
}

/* Each case starts without bookmark files and with a home folder bookmark text it can fill in. */
static char *
start_case (const char *format)
{
	char *imported = g_strconcat (old_path, ".imported", NULL);

	g_unlink (shared_path);
	g_unlink (legacy_path);
	g_unlink (old_path);
	g_unlink (imported);
	g_free (imported);
	return format == NULL ? NULL : g_strdup_printf (format, home_uri, home_uri);
}

static void
assert_bookmark (NautilusBookmarkList *list, guint index, const char *uri, const char *name)
{
	NautilusBookmark *bookmark = nautilus_bookmark_list_item_at (list, index);
	char *bookmark_uri = nautilus_bookmark_get_uri (bookmark);
	char *bookmark_name = nautilus_bookmark_get_name (bookmark);

	g_assert_cmpstr (bookmark_uri, ==, uri);
	g_assert_cmpstr (bookmark_name, ==, name);
	g_free (bookmark_uri);
	g_free (bookmark_name);
}

static void
count_change (NautilusBookmarkList *list, gint32 *changes)
{
	(*changes)++;
}

/* Runs the main loop for the given time, or until a change arrives when stop_at_change is set. */
static void
run_main_loop (gint32 *changes, gint64 microseconds, gboolean stop_at_change)
{
	gint64 deadline = g_get_monotonic_time () + microseconds;

	while (g_get_monotonic_time () < deadline && !(stop_at_change && *changes > 0)) {
		if (!g_main_context_iteration (NULL, FALSE))
			g_usleep (1000);
	}
}

static void
test_read_names (void)
{
	char *contents = start_case ("%s Home label\n%s\n");
	write_file (shared_path, contents);
	char *default_name = nautilus_compute_title_for_uri (home_uri);

	NautilusBookmarkList *list = nautilus_bookmark_list_new ();
	g_assert_cmpuint (nautilus_bookmark_list_length (list), ==, 2);
	assert_bookmark (list, 0, home_uri, "Home label");
	assert_bookmark (list, 1, home_uri, default_name);
	g_object_unref (list);

	g_free (default_name);
	g_free (contents);
}

static void
test_save_to_legacy_file (void)
{
	char *contents = start_case ("%s\n");
	write_file (legacy_path, contents);

	NautilusBookmarkList *list = nautilus_bookmark_list_new ();
	NautilusBookmark *bookmark = nautilus_bookmark_new ("file:///", "Root");
	nautilus_bookmark_list_append (list, bookmark);
	g_object_unref (bookmark);
	g_object_unref (list);

	char *expected = g_strconcat (contents, "file:/// Root\n", NULL);
	assert_file (legacy_path, expected);
	g_assert_false (g_file_test (shared_path, G_FILE_TEST_EXISTS));
	g_free (expected);
	g_free (contents);
}

static void
test_save_labels_only_custom_names (void)
{
	char *contents = start_case ("%s\n%s Old\n");
	write_file (shared_path, contents);

	NautilusBookmarkList *list = nautilus_bookmark_list_new ();
	nautilus_bookmark_set_name (nautilus_bookmark_list_item_at (list, 1), "New");
	g_object_unref (list);

	char *expected = g_strdup_printf ("%s\n%s New\n", home_uri, home_uri);
	assert_file (shared_path, expected);
	g_free (expected);
	g_free (contents);
}

static void
test_import_nautilus_file (void)
{
	char *contents = start_case ("%s\n");
	write_file (shared_path, contents);
	char *xml = g_strdup_printf ("<?xml version=\"1.0\"?>\n<bookmarks><window geometry=\"300x400+0+0\"/>"
				     "<bookmark name=\"Home\" uri=\"%s\" icon_name=\"gnome-fs-home\"/>"
				     "<bookmark name=\"Root\" uri=\"file:///\"/></bookmarks>\n", home_uri);
	write_file (old_path, xml);

	NautilusBookmarkList *list = nautilus_bookmark_list_new ();
	g_assert_cmpuint (nautilus_bookmark_list_length (list), ==, 2);
	assert_bookmark (list, 1, "file:///", "Root");
	g_object_unref (list);

	char *expected = g_strconcat (contents, "file:/// Root\n", NULL);
	assert_file (shared_path, expected);
	g_assert_false (g_file_test (old_path, G_FILE_TEST_EXISTS));
	char *imported = g_strconcat (old_path, ".imported", NULL);
	assert_file (imported, xml);

	g_free (imported);
	g_free (expected);
	g_free (xml);
	g_free (contents);
}

static void
test_reload_after_outside_change (void)
{
	char *contents = start_case ("%s\n");
	write_file (shared_path, contents);
	gint32 changes = 0;

	NautilusBookmarkList *list = nautilus_bookmark_list_new ();
	g_signal_connect (list, "contents_changed", G_CALLBACK (count_change), &changes);
	write_file (shared_path, "file:/// Root\n");
	run_main_loop (&changes, 5 * G_USEC_PER_SEC, TRUE);

	g_assert_cmpint (changes, ==, 1);
	g_assert_cmpuint (nautilus_bookmark_list_length (list), ==, 1);
	assert_bookmark (list, 0, "file:///", "Root");
	g_object_unref (list);
	g_free (contents);
}

static void
test_no_reload_after_own_save (void)
{
	char *contents = start_case ("%s\n");
	write_file (shared_path, contents);
	gint32 changes = 0;

	NautilusBookmarkList *list = nautilus_bookmark_list_new ();
	NautilusBookmark *bookmark = nautilus_bookmark_new ("file:///", "Root");
	nautilus_bookmark_list_append (list, bookmark);
	g_object_unref (bookmark);
	g_signal_connect (list, "contents_changed", G_CALLBACK (count_change), &changes);
	run_main_loop (&changes, G_USEC_PER_SEC, FALSE);

	g_assert_cmpint (changes, ==, 0);
	g_object_unref (list);
	g_free (contents);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	gnome_vfs_init ();
	g_assert_true (bonobo_init (&argc, argv));
	/* Metadata is read in this process, as in the self-checks, instead of through an activated server. */
	nautilus_directory_use_self_contained_metafile_factory ();
	nautilus_global_preferences_init ();

	shared_path = g_build_filename (g_get_user_config_dir (), "gtk-3.0", "bookmarks", NULL);
	legacy_path = g_build_filename (g_get_home_dir (), ".gtk-bookmarks", NULL);
	char *user_directory = nautilus_get_user_directory ();
	old_path = g_build_filename (user_directory, "bookmarks.xml", NULL);
	g_free (user_directory);
	home_uri = g_filename_to_uri (g_get_home_dir (), NULL, NULL);

	g_test_add_func ("/bookmark-list/read-names", test_read_names);
	g_test_add_func ("/bookmark-list/save-to-legacy-file", test_save_to_legacy_file);
	g_test_add_func ("/bookmark-list/save-labels-only-custom-names", test_save_labels_only_custom_names);
	g_test_add_func ("/bookmark-list/import-nautilus-file", test_import_nautilus_file);
	g_test_add_func ("/bookmark-list/reload-after-outside-change", test_reload_after_outside_change);
	g_test_add_func ("/bookmark-list/no-reload-after-own-save", test_no_reload_after_own_save);
	return g_test_run ();
}
