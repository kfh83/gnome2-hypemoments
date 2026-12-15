/* Tests for theme symlinking into ~/.themes and prefix/XDG theme discovery */

#include <config.h>

#include <unistd.h>
#include <glib/gstdio.h>
#include <libgnomevfs/gnome-vfs.h>

#include "theme-link.h"
#include "gnome-theme-info.h"

static char *fake_home;
static char *fake_datadir;
static char *fake_xdg_data;

static void
write_text (const char *path, const char *content)
{
	g_autofree char *dir = g_path_get_dirname (path);
	g_autoptr (GError) err = NULL;

	g_assert_cmpint (g_mkdir_with_parents (dir, 0755), ==, 0);
	g_assert_true (g_file_set_contents (path, content, -1, &err));
	g_assert_no_error (err);
}

static void
test_theme_link (void)
{
	g_autofree char *prefix_gtkrc = g_build_filename (fake_datadir, "themes", "PrefixTheme", "gtk-2.0", "gtkrc", NULL);
	g_autofree char *prefix_theme = g_build_filename (fake_datadir, "themes", "PrefixTheme", NULL);
	g_autofree char *no_gtk_dir = g_build_filename (fake_datadir, "themes", "MetaOnly", "metacity-1", "metacity-theme-1.xml", NULL);
	g_autofree char *home_link = g_build_filename (fake_home, ".themes", "PrefixTheme", NULL);
	g_autofree char *home_meta = g_build_filename (fake_home, ".themes", "MetaOnly", NULL);
	g_autofree char *user_dir = g_build_filename (fake_home, ".themes", "UserTheme", "gtk-2.0", "gtkrc", NULL);
	g_autofree char *prefix_user = g_build_filename (fake_datadir, "themes", "UserTheme", "gtk-2.0", "gtkrc", NULL);
	g_autofree char *user_theme_path = g_build_filename (fake_home, ".themes", "UserTheme", NULL);
	g_autofree char *target = NULL;
	g_autoptr (GError) err = NULL;

	write_text (prefix_gtkrc, "# test gtkrc\n");
	write_text (no_gtk_dir, "<metacity_theme/>\n");
	write_text (user_dir, "# user copy\n");
	write_text (prefix_user, "# prefix copy\n");

	/* Creates symlink for prefix GTK theme. */
	gnome_theme_ensure_gtk_link ("PrefixTheme", fake_datadir);
	g_assert_true (g_file_test (home_link, G_FILE_TEST_IS_SYMLINK));
	target = g_file_read_link (home_link, &err);
	g_assert_no_error (err);
	g_assert_cmpstr (target, ==, prefix_theme);
	g_clear_pointer (&target, g_free);

	/* Replaces broken symlink cleanly. */
	g_assert_cmpint (g_unlink (home_link), ==, 0);
	g_assert_cmpint (symlink ("/nonexistent/old/theme", home_link), ==, 0);
	gnome_theme_ensure_gtk_link ("PrefixTheme", fake_datadir);
	target = g_file_read_link (home_link, &err);
	g_assert_no_error (err);
	g_assert_cmpstr (target, ==, prefix_theme);
	g_clear_pointer (&target, g_free);

	/* Never overwrites a real user directory in ~/.themes. */
	gnome_theme_ensure_gtk_link ("UserTheme", fake_datadir);
	g_assert_true (g_file_test (user_theme_path, G_FILE_TEST_IS_DIR));
	g_assert_false (g_file_test (user_theme_path, G_FILE_TEST_IS_SYMLINK));

	/* Skips themes without gtk-2.0 and rejects path traversal. */
	gnome_theme_ensure_gtk_link ("MetaOnly", fake_datadir);
	g_assert_false (g_file_test (home_meta, G_FILE_TEST_EXISTS));
	gnome_theme_ensure_gtk_link ("../PrefixTheme", fake_datadir);
	gnome_theme_ensure_gtk_link ("a/b", fake_datadir);
	gnome_theme_ensure_gtk_link ("", fake_datadir);
	gnome_theme_ensure_gtk_link (NULL, fake_datadir);
}

static void
test_theme_discovery (void)
{
	g_autofree char *prefix_meta = g_build_filename (fake_datadir, "themes", "PrefixMeta", "index.theme", NULL);
	g_autofree char *prefix_icon = g_build_filename (fake_datadir, "icons", "PrefixIcons", "index.theme", NULL);
	g_autofree char *bridge_icon = g_build_filename (fake_xdg_data, "icons", "BridgedIcons", "index.theme", NULL);
	GnomeThemeInfo *gtk_info;
	GnomeThemeMetaInfo *meta_info;
	GnomeThemeInfo *icon_info;

	write_text (prefix_meta,
		"[Desktop Entry]\n"
		"Type=X-GNOME-Metatheme\n"
		"Name=PrefixMeta\n"
		"Comment=Test meta theme\n"
		"[X-GNOME-Metatheme]\n"
		"GtkTheme=PrefixTheme\n"
		"MetacityTheme=MetaOnly\n"
		"IconTheme=PrefixIcons\n");
	write_text (prefix_icon,
		"[Icon Theme]\n"
		"Name=PrefixIcons\n"
		"Directories=16x16\n"
		"[16x16]\n"
		"Size=16\n");
	write_text (bridge_icon,
		"[Icon Theme]\n"
		"Name=BridgedIcons\n"
		"Directories=16x16\n"
		"[16x16]\n"
		"Size=16\n");

	g_assert_true (gnome_vfs_init ());
	gnome_theme_init (NULL);

	gtk_info = gnome_theme_info_find ("PrefixTheme");
	g_assert_nonnull (gtk_info);
	g_assert_true (gtk_info->has_gtk);

	meta_info = gnome_theme_meta_info_find ("PrefixMeta");
	g_assert_nonnull (meta_info);
	g_assert_cmpstr (meta_info->gtk_theme_name, ==, "PrefixTheme");

	icon_info = gnome_theme_icon_info_find ("PrefixIcons");
	g_assert_nonnull (icon_info);

	icon_info = gnome_theme_icon_info_find ("BridgedIcons");
	g_assert_nonnull (icon_info);

	gnome_vfs_shutdown ();
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_nonnull (folder);

	fake_home = g_build_filename (folder, "home", NULL);
	fake_datadir = g_build_filename (folder, "share", NULL);
	fake_xdg_data = g_build_filename (folder, "xdg-data", NULL);

	g_assert_cmpint (g_mkdir_with_parents (fake_home, 0755), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (fake_datadir, 0755), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (fake_xdg_data, 0755), ==, 0);

	g_setenv ("HOME", fake_home, TRUE);
	g_setenv ("XDG_DATA_HOME", fake_xdg_data, TRUE);
	g_setenv ("TEST_THEME_DATADIR", fake_datadir, TRUE);
	g_unsetenv ("GTK_DATA_PREFIX");

	g_test_add_func ("/theme/link", test_theme_link);
	g_test_add_func ("/theme/discovery", test_theme_discovery);
	status = g_test_run ();

	g_free (fake_home);
	g_free (fake_datadir);
	g_free (fake_xdg_data);
	return status;
}
