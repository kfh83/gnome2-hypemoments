/* Tests for gnome-theme-installer: tar.gz extraction with spaces, file_theme_type NUL buffer, cleanup_tmp_dir */

#include <config.h>
#include <glib/gstdio.h>

#include "../capplets/theme-switcher/gnome-theme-installer.c"

void
gnome_theme_details_reread_themes_from_disk (void)
{
}

static char *fake_home;

static void
test_installer_extract_detect_cleanup (void)
{
	g_autofree char *stage = g_build_filename (fake_home, "stage", NULL);
	g_autofree char *theme_dir = g_build_filename (stage, "SpaceTheme", NULL);
	g_autofree char *gtk_dir = g_build_filename (theme_dir, "gtk-2.0", NULL);
	g_autofree char *gtkrc = g_build_filename (gtk_dir, "gtkrc", NULL);
	g_autofree char *index_theme = g_build_filename (theme_dir, "index.theme", NULL);
	g_autofree char *tarball = g_build_filename (fake_home, "my space theme.tar.gz", NULL);
	g_autofree char *tmp_dir = g_build_filename (fake_home, ".themes", ".theme-test", NULL);
	g_autofree char *extracted = g_build_filename (tmp_dir, "SpaceTheme", NULL);
	g_autoptr (GError) err = NULL;
	theme_properties props = { 0 };
	int status = 0;

	g_assert_cmpint (g_mkdir_with_parents (gtk_dir, 0755), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (tmp_dir, 0755), ==, 0);
	g_assert_true (g_file_set_contents (gtkrc, "# gtkrc\n", -1, &err));
	g_assert_no_error (err);
	g_assert_true (g_file_set_contents (index_theme,
		"[Desktop Entry]\n"
		"Name=SpaceTheme\n"
		"[X-GNOME-Metatheme]\n"
		"GtkTheme=SpaceTheme\n", -1, &err));
	g_assert_no_error (err);

	/* Pack a real .tar.gz archive whose path contains spaces. */
	{
		char *argv[] = { "tar", "-czf", tarball, "-C", stage, "SpaceTheme", NULL };
		g_assert_true (g_spawn_sync (NULL, argv, NULL, G_SPAWN_SEARCH_PATH,
		                             NULL, NULL, NULL, NULL, &status, &err));
		g_assert_no_error (err);
		g_assert_cmpint (status, ==, 0);
	}

	props.target_tmp_dir = tmp_dir;
	props.filename = tarball;

	/* Previously g_shell_quote() inside double quotes inside sh -c '...' broke every archive. */
	g_assert_true (transfer_done_targz_idle_cb (&props));
	g_assert_true (g_file_test (extracted, G_FILE_TEST_IS_DIR));

	/* file_theme_type() reads index.theme with gnome_vfs_read_entire_file(). */
	g_assert_cmpint (file_theme_type (extracted), ==, THEME_GNOME);

	/* An unreadable index.theme makes gnome_vfs_read_entire_file() fail and leave
	 * file_contents == NULL; old code passed NULL to g_pattern_match_string(). */
	{
		g_autofree char *bad_dir = g_build_filename (fake_home, "unreadable-theme", NULL);
		g_autofree char *bad_index = g_build_filename (bad_dir, "index.theme", NULL);

		g_assert_cmpint (g_mkdir_with_parents (bad_dir, 0755), ==, 0);
		g_assert_true (g_file_set_contents (bad_index, "[Desktop Entry]\n", -1, &err));
		g_assert_no_error (err);
		g_assert_cmpint (g_chmod (bad_index, 0000), ==, 0);
		g_assert_cmpint (file_theme_type (bad_dir), ==, THEME_INVALID);
		g_chmod (bad_index, 0644);
	}

	/* cleanup_tmp_dir() recursively deletes a non-empty temp dir via gnome_vfs_xfer_delete_list().
	 * Previously args 2 and 3 (error_mode and xfer_options) were swapped so deletion failed! */
	cleanup_tmp_dir (&props);
	g_assert_false (g_file_test (tmp_dir, G_FILE_TEST_EXISTS));
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_nonnull (folder);

	fake_home = g_build_filename (folder, "home", NULL);
	g_assert_cmpint (g_mkdir_with_parents (fake_home, 0755), ==, 0);
	g_setenv ("HOME", fake_home, TRUE);

	gtk_init (&argc, &argv);
	g_assert_true (gnome_vfs_init ());

	g_test_add_func ("/theme-installer/extract-detect-cleanup", test_installer_extract_detect_cleanup);
	status = g_test_run ();

	gnome_vfs_shutdown ();
	g_free (fake_home);
	return status;
}
