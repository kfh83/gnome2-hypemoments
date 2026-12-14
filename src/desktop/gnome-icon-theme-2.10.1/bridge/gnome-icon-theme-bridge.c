/* Makes a theme that gives the icons of a modern theme the names that GNOME 2 programs ask for.
 *
 * The new theme holds only links. It inherits from the modern theme and then from the gnome theme, so a name that the modern
 * theme has no icon for shows the original one. */
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <glib/gstdio.h>
#include "icon-theme.h"

#define BRIDGE_PREFIX "gnome-bridge-"
#define MIME_PREFIX "gnome-mime-"

typedef struct {
	char       *path;	/* Where the new theme is made */
	GKeyFile   *index;
	GPtrArray  *folders;
	GHashTable *names;	/* The old names that have their icon */
	GPtrArray  *themes;	/* The modern theme and the ones that it inherits from */
} Bridge;

/* Removes a folder without following links. */
static void
remove_tree (const char *path)
{
	if (!g_file_test (path, G_FILE_TEST_IS_SYMLINK) && g_file_test (path, G_FILE_TEST_IS_DIR)) {
		g_autoptr (GDir) dir = g_dir_open (path, 0, NULL);
		const char *name;

		while (dir != NULL && (name = g_dir_read_name (dir))) {
			g_autofree char *child = g_build_filename (path, name, NULL);

			remove_tree (child);
		}
	}
	g_remove (path);
}

static gboolean
set_errno_error (GError **error, const char *path)
{
	int code = errno;

	g_set_error (error, G_FILE_ERROR, g_file_error_from_errno (code), "%s: %s", path, g_strerror (code));
	return FALSE;
}

/* Loads a theme and the ones that it inherits from. */
static gboolean
load_themes (Bridge *bridge, const char *name, GPtrArray *icon_folders, GError **error)
{
	IconTheme *theme;
	g_auto (GStrv) parents = NULL;
	char **parent;
	guint i;

	for (i = 0; i < bridge->themes->len; i++)
		if (g_str_equal (((IconTheme *) g_ptr_array_index (bridge->themes, i))->name, name))
			return TRUE;

	theme = icon_theme_load (name, icon_folders, error);
	if (theme == NULL)
		return FALSE;
	g_ptr_array_add (bridge->themes, theme);

	parents = icon_theme_list (theme, "Inherits");
	for (parent = parents; *parent; parent++)
		/* The new theme inherits from these two last. A parent that isn't installed is no reason to stop. */
		if (**parent != '\0' && !g_str_equal (*parent, "gnome") && !g_str_equal (*parent, "hicolor"))
			load_themes (bridge, *parent, icon_folders, NULL);
	return TRUE;
}

/* The folder of the new theme for the icons of a folder of a modern theme. Its size and the like are the same. */
static gboolean
add_folder (Bridge *bridge, IconTheme *theme, gsize folder, const char *name, GError **error)
{
	const char *group = g_ptr_array_index (theme->folders, folder);
	g_autofree char *path = g_build_filename (bridge->path, name, NULL);
	g_auto (GStrv) keys = NULL;
	char **key;

	if (g_key_file_has_group (bridge->index, name))
		return TRUE;
	if (g_mkdir_with_parents (path, 0755) != 0)
		return set_errno_error (error, path);

	keys = g_key_file_get_keys (theme->index, group, NULL, NULL);
	for (key = keys; *key; key++) {
		g_autofree char *value = g_key_file_get_value (theme->index, group, *key, NULL);

		g_key_file_set_value (bridge->index, name, *key, value);
	}
	g_ptr_array_add (bridge->folders, g_strdup (name));
	return TRUE;
}

/* Gives an icon of a modern theme an old name, unless the name has an icon already. */
static gboolean
add_links (Bridge *bridge, IconTheme *theme, const char *modern, const char *old, GError **error)
{
	GPtrArray *files = g_hash_table_lookup (theme->icons, modern);
	guint i;

	if (files == NULL || g_hash_table_contains (theme->icons, old) || !g_hash_table_add (bridge->names, g_strdup (old)))
		return TRUE;

	for (i = 0; i < files->len; i++) {
		Icon *icon = g_ptr_array_index (files, i);
		g_autofree char *folder = g_build_filename (theme->name, g_ptr_array_index (theme->folders, icon->folder), NULL);
		g_autofree char *file = g_strconcat (old, strrchr (icon->path, '.'), NULL);
		g_autofree char *link = g_build_filename (bridge->path, folder, file, NULL);

		if (!add_folder (bridge, theme, icon->folder, folder, error))
			return FALSE;
		/* An icon that is there already comes from a folder that goes first. */
		if (symlink (icon->path, link) != 0 && errno != EEXIST)
			return set_errno_error (error, link);
	}
	return TRUE;
}

/* GNOME 2 asks for the icon of a type by the type with a prefix. */
static gboolean
add_mime_links (Bridge *bridge, IconTheme *theme, GError **error)
{
	GHashTableIter iter;
	gpointer name, files;

	g_hash_table_iter_init (&iter, theme->icons);
	while (g_hash_table_iter_next (&iter, &name, &files)) {
		Icon *icon = g_ptr_array_index ((GPtrArray *) files, 0);
		g_autofree char *old = g_strconcat (MIME_PREFIX, name, NULL);

		if (icon_theme_is_mime_folder (theme, icon->folder) && !g_str_has_suffix (name, "-symbolic") &&
		    !add_links (bridge, theme, name, old, error))
			return FALSE;
	}
	return TRUE;
}

static gboolean
add_table_links (Bridge *bridge, IconTheme *theme, char **lines, GError **error)
{
	char **line;

	for (line = lines; *line; line++) {
		g_auto (GStrv) names = NULL;
		gsize i;

		if (**line == '#' || **line == '\0')
			continue;
		names = g_strsplit (*line, " ", -1);
		for (i = 1; names[i] != NULL; i++)
			if (!add_links (bridge, theme, names[0], names[i], error))
				return FALSE;
	}
	return TRUE;
}

static gboolean
write_index (Bridge *bridge, const char *theme, GError **error)
{
	g_autofree char *path = g_build_filename (bridge->path, "index.theme", NULL);
	g_autofree char *inherits = g_strconcat (theme, ",gnome", NULL);
	g_autofree char *directories = NULL;

	g_ptr_array_add (bridge->folders, NULL);
	directories = g_strjoinv (",", (char **) bridge->folders->pdata);
	g_key_file_set_string (bridge->index, "Icon Theme", "Name", theme);
	g_key_file_set_string (bridge->index, "Icon Theme", "Comment", "[!] Icons for GNOME 2 programs");
	g_key_file_set_string (bridge->index, "Icon Theme", "Inherits", inherits);
	g_key_file_set_string (bridge->index, "Icon Theme", "Directories", directories);
	g_key_file_set_boolean (bridge->index, "Icon Theme", "Hidden", TRUE);
	return g_key_file_save_to_file (bridge->index, path, error);
}

/* Puts the finished theme in the place of the one from an earlier run. */
static gboolean
replace_theme (const char *made, const char *place, GError **error)
{
	g_autofree char *earlier = g_strconcat (made, "-earlier", NULL);

	if (g_rename (place, earlier) != 0 && errno != ENOENT)
		return set_errno_error (error, place);
	if (g_rename (made, place) != 0) {
		set_errno_error (error, place);
		g_rename (earlier, place);
		return FALSE;
	}
	remove_tree (earlier);
	return TRUE;
}

static gboolean
make_bridge (Bridge *bridge, const char *theme, const char *folder, char **lines, GError **error)
{
	g_autofree char *name = g_strconcat (BRIDGE_PREFIX, theme, NULL);
	g_autofree char *place = g_build_filename (folder, name, NULL);
	guint i;

	if (g_mkdir_with_parents (folder, 0755) != 0)
		return set_errno_error (error, folder);
	bridge->path = g_build_filename (folder, ".gnome-bridge-XXXXXX", NULL);
	if (g_mkdtemp_full (bridge->path, 0755) == NULL)
		return set_errno_error (error, folder);

	for (i = 0; i < bridge->themes->len; i++) {
		IconTheme *modern = g_ptr_array_index (bridge->themes, i);

		if (!add_mime_links (bridge, modern, error) || !add_table_links (bridge, modern, lines, error))
			return FALSE;
	}

	if (bridge->folders->len == 0) {
		/* The theme has none of the modern names, so programs can use it as it is. */
		remove_tree (place);
		puts (theme);
		return TRUE;
	}
	if (!write_index (bridge, theme, error) || !replace_theme (bridge->path, place, error))
		return FALSE;
	puts (name);
	return TRUE;
}

int
main (int argc, char **argv)
{
	static char **arguments;
	static const GOptionEntry options[] = {
		{ G_OPTION_REMAINING, 0, 0, G_OPTION_ARG_STRING_ARRAY, &arguments, NULL, "THEME" },
		G_OPTION_ENTRY_NULL
	};
	g_autoptr (GOptionContext) context = g_option_context_new (NULL);
	g_autoptr (GError) error = NULL;
	g_autoptr (GPtrArray) icon_folders = NULL;
	g_autoptr (GBytes) table = NULL;
	g_autofree char *folder = NULL;
	g_auto (GStrv) lines = NULL;
	Bridge bridge = { 0 };
	gboolean done;

	g_option_context_add_main_entries (context, options, NULL);
	g_option_context_set_summary (context,
		"[!] Makes the icon theme THEME usable for GNOME 2 programs and prints the name of the theme to choose.\n"
		"[!] Run it again after THEME changes.");
	if (!g_option_context_parse (context, &argc, &argv, &error)) {
		g_printerr ("%s\n", error->message);
		return 2;
	}
	if (arguments == NULL || arguments[1] != NULL || *arguments[0] == '\0' || *arguments[0] == '.' ||
	    strpbrk (arguments[0], "/,") != NULL) {
		g_printerr ("[!] Give the name of one icon theme, such as breeze.\n");
		return 2;
	}
	if (g_str_equal (arguments[0], "gnome") || g_str_equal (arguments[0], "hicolor") ||
	    g_str_has_prefix (arguments[0], BRIDGE_PREFIX)) {
		/* These have the old names. */
		puts (arguments[0]);
		return 0;
	}

	table = g_resources_lookup_data ("/org/gnome/icon-theme/icon-names.txt", G_RESOURCE_LOOKUP_FLAGS_NONE, &error);
	g_assert_no_error (error);
	lines = g_strsplit (g_bytes_get_data (table, NULL), "\n", -1);

	icon_folders = icon_folders_new ();
	folder = g_build_filename (g_get_user_data_dir (), "icons", NULL);
	bridge.index = g_key_file_new ();
	bridge.folders = g_ptr_array_new_with_free_func (g_free);
	bridge.names = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	bridge.themes = g_ptr_array_new_with_free_func ((GDestroyNotify) icon_theme_free);

	done = load_themes (&bridge, arguments[0], icon_folders, &error) &&
	       make_bridge (&bridge, arguments[0], folder, lines, &error);
	if (bridge.path != NULL)
		remove_tree (bridge.path);
	if (!done)
		g_printerr ("%s\n", error->message);

	g_free (bridge.path);
	g_key_file_unref (bridge.index);
	g_ptr_array_unref (bridge.folders);
	g_hash_table_unref (bridge.names);
	g_ptr_array_unref (bridge.themes);
	g_strfreev (arguments);
	return done ? 0 : 1;
}
