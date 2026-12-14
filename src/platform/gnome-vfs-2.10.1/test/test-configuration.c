/* Which folder of module settings wins when several name the same method. */
#include <glib/gstdio.h>
#include "gnome-vfs-configuration.h"

static void
write_settings (const char *folder, const char *text)
{
	g_autofree char *path = g_build_filename (folder, "test.conf", NULL);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_true (g_file_set_contents (path, text, -1, NULL));
}

static const char *
get_module (const char *method)
{
	return _gnome_vfs_configuration_get_module_path (method, NULL, NULL);
}

static void
test_order (void)
{
	g_assert_cmpstr (get_module ("one"), ==, "installed");
	g_assert_cmpstr (get_module ("two"), ==, "home");
	g_assert_cmpstr (get_module ("three"), ==, "second");
	g_assert_cmpstr (get_module ("four"), ==, "first");
}

int
main (int argc, char **argv)
{
	int result;

	g_test_init (&argc, &argv, NULL);

	g_assert_cmpint (g_chdir (g_get_home_dir ()), ==, 0);
	write_settings ("installed/gnome-vfs-2.0/modules", "one: installed\ntwo: installed\nthree: installed\nfour: installed\n");
	write_settings (".gnome2/vfs/modules", "two: home\nthree: home\nfour: home\n");
	write_settings ("second", "three: second\nfour: second\n");
	write_settings ("first", "four: first\n");
	g_setenv ("GNOME_VFS_MODULE_CONFIG_PATH", "first:second", TRUE);
	g_assert_true (_gnome_vfs_configuration_init ());

	g_test_add_func ("/configuration/order", test_order);
	result = g_test_run ();

	_gnome_vfs_configuration_uninit ();
	return result;
}
