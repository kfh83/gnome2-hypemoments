#include <config.h>
#include "theme-parser.h"
#include "util.h"
#include <glib/gstdio.h>
#include <string.h>
#include <unistd.h>

static void
test_shipped_themes_load (void)
{
	const char *names[] = { "AgingGorilla", "Atlanta", "Bright", "Crux", "Esco", "Metabox", "Simple" };

	/* With debugging on, the loader reads the themes folder of the current folder first. */
	g_assert_cmpint (chdir (SOURCE_DIR), ==, 0);
	for (size_t i = 0; i < G_N_ELEMENTS (names); i++) {
		GError *error = NULL;
		MetaTheme *theme = meta_theme_load (names[i], &error);

		g_assert_no_error (error);
		g_assert_nonnull (theme);
		meta_theme_free (theme);
	}
}

static void
test_unknown_menu_icon_function_is_rejected (void)
{
	g_autofree char *atlanta = NULL;
	g_autofree char *folder = g_dir_make_tmp ("metacity-theme-XXXXXX", NULL);
	g_autofree char *theme_folder = g_build_filename (folder, "themes", "Bogus", NULL);
	g_autofree char *theme_file = g_build_filename (theme_folder, "metacity-theme-1.xml", NULL);
	const char *known = "<menu_icon function=\"close\" state=\"normal\" draw_ops=\"close_button\"/>";
	GError *error = NULL;
	MetaTheme *theme;

	/* The shipped Atlanta theme, which uses no image files, with one more menu icon whose function doesn't exist. */
	g_assert_true (g_file_get_contents (SOURCE_DIR "/themes/Atlanta/metacity-theme-1.xml", &atlanta, NULL, NULL));
	char *spot = strstr (atlanta, known);
	g_assert_nonnull (spot);
	spot += strlen (known);
	g_autofree char *bogus = g_strdup_printf ("%.*s\n<menu_icon function=\"bogus\" state=\"normal\" draw_ops=\"close_button\"/>%s",
	                                          (int) (spot - atlanta), atlanta, spot);

	g_assert_cmpint (g_mkdir_with_parents (theme_folder, 0700), ==, 0);
	g_assert_true (g_file_set_contents (theme_file, bogus, -1, NULL));
	g_assert_cmpint (chdir (folder), ==, 0);

	theme = meta_theme_load ("Bogus", &error);
	g_assert_null (theme);
	g_assert_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_PARSE);
	g_assert_nonnull (strstr (error->message, "\"bogus\""));
	g_error_free (error);

	g_assert_cmpint (g_unlink (theme_file), ==, 0);
	g_assert_cmpint (g_rmdir (theme_folder), ==, 0);
	g_free (theme_folder);
	theme_folder = g_build_filename (folder, "themes", NULL);
	g_assert_cmpint (g_rmdir (theme_folder), ==, 0);
	g_assert_cmpint (g_rmdir (folder), ==, 0);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	meta_set_debugging (TRUE);

	g_test_add_func ("/themes/shipped-themes-load", test_shipped_themes_load);
	g_test_add_func ("/themes/unknown-menu-icon-function-is-rejected", test_unknown_menu_icon_function_is_rejected);

	return g_test_run ();
}
