#include <config.h>
#include <libnautilus-private/nautilus-file-utilities.h>
#include <libnautilus-private/nautilus-global-preferences.h>
#include <glib/gstdio.h>

/* Writes the xdg-user-dirs file in the private home, or removes it when contents is NULL. GLib reads the file once
 * per process, so each case runs in a process of its own. */
static void
set_user_dirs (const char *contents)
{
	char *config = g_build_filename (g_get_home_dir (), ".config", NULL);
	char *file = g_build_filename (config, "user-dirs.dirs", NULL);

	if (contents == NULL) {
		g_unlink (file);
	} else {
		g_assert_cmpint (g_mkdir_with_parents (config, 0700), ==, 0);
		g_assert_true (g_file_set_contents (file, contents, -1, NULL));
	}

	g_free (file);
	g_free (config);
}

static void
check_desktop_directory (const char *name)
{
	char *expected = g_build_filename (g_get_home_dir (), name, NULL);
	char *desktop = nautilus_get_desktop_directory ();

	g_assert_cmpstr (desktop, ==, expected);
	g_assert_true (g_file_test (desktop, G_FILE_TEST_IS_DIR));

	g_free (desktop);
	g_free (expected);
}

static void
test_xdg_desktop_folder (void)
{
	if (g_test_subprocess ()) {
		set_user_dirs ("XDG_DESKTOP_DIR=\"$HOME/Schreibtisch\"\n");
		check_desktop_directory ("Schreibtisch");
		return;
	}
	g_test_trap_subprocess (NULL, 0, G_TEST_SUBPROCESS_INHERIT_STDOUT | G_TEST_SUBPROCESS_INHERIT_STDERR);
	g_test_trap_assert_passed ();
}

static void
test_default_desktop_folder (void)
{
	if (g_test_subprocess ()) {
		set_user_dirs (NULL);
		check_desktop_directory ("Desktop");
		return;
	}
	g_test_trap_subprocess (NULL, 0, G_TEST_SUBPROCESS_INHERIT_STDOUT | G_TEST_SUBPROCESS_INHERIT_STDERR);
	g_test_trap_assert_passed ();
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	nautilus_global_preferences_init ();
	g_test_add_func ("/desktop-directory/xdg", test_xdg_desktop_folder);
	g_test_add_func ("/desktop-directory/default", test_default_desktop_folder);
	return g_test_run ();
}
