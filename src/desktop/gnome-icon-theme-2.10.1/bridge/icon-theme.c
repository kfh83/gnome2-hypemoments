#include "icon-theme.h"

#define THEME_GROUP "Icon Theme"

GPtrArray *
icon_folders_new (void)
{
	GPtrArray *folders = g_ptr_array_new_with_free_func (g_free);
	const char * const *data;

	g_ptr_array_add (folders, g_build_filename (g_get_home_dir (), ".icons", NULL));
	g_ptr_array_add (folders, g_build_filename (g_get_user_data_dir (), "icons", NULL));
	for (data = g_get_system_data_dirs (); *data; data++)
		g_ptr_array_add (folders, g_build_filename (*data, "icons", NULL));
	return folders;
}

static void
icon_free (gpointer data)
{
	Icon *icon = data;

	g_free (icon->path);
	g_free (icon);
}

static void
add_icons (IconTheme *theme, const char *path, gsize folder)
{
	g_autoptr (GDir) dir = g_dir_open (path, 0, NULL);
	const char *file;

	if (dir == NULL)
		return;

	while ((file = g_dir_read_name (dir))) {
		const char *suffix = strrchr (file, '.');
		char *name;
		GPtrArray *files;
		Icon *icon;

		if (suffix == NULL || !(g_str_equal (suffix, ".png") || g_str_equal (suffix, ".svg") || g_str_equal (suffix, ".xpm")))
			continue;

		name = g_strndup (file, suffix - file);
		files = g_hash_table_lookup (theme->icons, name);
		if (files == NULL) {
			files = g_ptr_array_new_with_free_func (icon_free);
			g_hash_table_insert (theme->icons, name, files);
		} else
			g_free (name);

		icon = g_new (Icon, 1);
		icon->path = g_build_filename (path, file, NULL);
		icon->folder = folder;
		g_ptr_array_add (files, icon);
	}
}

char **
icon_theme_list (IconTheme *theme, const char *key)
{
	g_autofree char *value = g_key_file_get_string (theme->index, THEME_GROUP, key, NULL);
	char **items = g_strsplit (value ? value : "", ",", -1);
	char **item;

	for (item = items; *item; item++)
		g_strstrip (*item);
	return items;
}

gboolean
icon_theme_is_mime_folder (IconTheme *theme, gsize folder)
{
	g_autofree char *context = g_key_file_get_string (theme->index, g_ptr_array_index (theme->folders, folder), "Context", NULL);

	return context != NULL && g_ascii_strcasecmp (context, "MimeTypes") == 0;
}

IconTheme *
icon_theme_load (const char *name, GPtrArray *icon_folders, GError **error)
{
	IconTheme *theme;
	g_auto (GStrv) folders = NULL;
	gsize i, j;

	theme = g_new0 (IconTheme, 1);
	theme->name = g_strdup (name);
	theme->index = g_key_file_new ();
	theme->folders = g_ptr_array_new_with_free_func (g_free);
	theme->icons = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, (GDestroyNotify) g_ptr_array_unref);

	/* The first index counts, and the icons can be spread over all the folders. */
	for (i = 0; i < icon_folders->len; i++) {
		g_autofree char *path = g_build_filename (g_ptr_array_index (icon_folders, i), name, "index.theme", NULL);

		if (!g_file_test (path, G_FILE_TEST_EXISTS))
			continue;
		if (g_key_file_load_from_file (theme->index, path, G_KEY_FILE_KEEP_TRANSLATIONS, error))
			break;
		g_prefix_error (error, "%s: ", path);
		icon_theme_free (theme);
		return NULL;
	}
	if (i == icon_folders->len) {
		g_set_error (error, G_FILE_ERROR, G_FILE_ERROR_NOENT, "[!] No icon theme %s is installed.", name);
		icon_theme_free (theme);
		return NULL;
	}

	folders = icon_theme_list (theme, "Directories");
	for (i = 0; folders[i] != NULL; i++) {
		/* GTK 2 doesn't know the key Scale and would take an icon of these for one of the plain size. */
		if (!g_key_file_has_group (theme->index, folders[i]) || g_key_file_get_integer (theme->index, folders[i], "Scale", NULL) > 1)
			continue;

		for (j = 0; j < icon_folders->len; j++) {
			g_autofree char *path = g_build_filename (g_ptr_array_index (icon_folders, j), name, folders[i], NULL);

			add_icons (theme, path, theme->folders->len);
		}
		g_ptr_array_add (theme->folders, g_strdup (folders[i]));
	}
	return theme;
}

void
icon_theme_free (IconTheme *theme)
{
	g_free (theme->name);
	g_key_file_unref (theme->index);
	g_ptr_array_unref (theme->folders);
	g_hash_table_unref (theme->icons);
	g_free (theme);
}
