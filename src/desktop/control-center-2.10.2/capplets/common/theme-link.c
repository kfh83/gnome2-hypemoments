/* theme-link.c - Symlink prefix GTK themes into ~/.themes for system GTK 2. */

#include <config.h>
#include "theme-link.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <glib/gstdio.h>

void
gnome_theme_ensure_gtk_link (const gchar *theme_name, const gchar *datadir)
{
	gchar *prefix_theme;
	gchar *prefix_gtk2;
	gchar *sys_gtk2;
	gchar *user_themes_dir;
	gchar *user_theme;

	if (theme_name == NULL || theme_name[0] == '\0' ||
	    strcmp (theme_name, ".") == 0 || strcmp (theme_name, "..") == 0 ||
	    strchr (theme_name, '/') != NULL)
		return;

	if (datadir == NULL || datadir[0] == '\0' || strcmp (datadir, "/usr/share") == 0)
		return;

	prefix_theme = g_build_filename (datadir, "themes", theme_name, NULL);
	prefix_gtk2 = g_build_filename (prefix_theme, "gtk-2.0", NULL);
	if (!g_file_test (prefix_gtk2, G_FILE_TEST_IS_DIR)) {
		g_free (prefix_gtk2);
		g_free (prefix_theme);
		return;
	}
	g_free (prefix_gtk2);

	/* System GTK 2 already reads /usr/share/themes without a symlink. */
	sys_gtk2 = g_build_filename ("/usr/share/themes", theme_name, "gtk-2.0", NULL);
	if (g_file_test (sys_gtk2, G_FILE_TEST_IS_DIR)) {
		g_free (sys_gtk2);
		g_free (prefix_theme);
		return;
	}
	g_free (sys_gtk2);

	user_themes_dir = g_build_filename (g_get_home_dir (), ".themes", NULL);
	user_theme = g_build_filename (user_themes_dir, theme_name, NULL);

	/* Keep any valid existing user directory or symlink; replace only missing or broken links. */
	if (g_file_test (user_theme, G_FILE_TEST_EXISTS)) {
		g_free (user_theme);
		g_free (user_themes_dir);
		g_free (prefix_theme);
		return;
	}
	if (g_file_test (user_theme, G_FILE_TEST_IS_SYMLINK))
		g_unlink (user_theme);

	if (g_mkdir_with_parents (user_themes_dir, 0755) == 0) {
		if (symlink (prefix_theme, user_theme) != 0 && errno != EEXIST)
			g_warning ("Could not link GTK theme %s into %s: %s",
				   prefix_theme, user_theme, g_strerror (errno));
	}

	g_free (user_theme);
	g_free (user_themes_dir);
	g_free (prefix_theme);
}
