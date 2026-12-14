#include "files.h"

#include <gio/gio.h>
#include <glib/gstdio.h>
#include <libgnomevfs/gnome-vfs.h>

static char *root;

void
files_start(int *argc, char ***argv)
{
	GError *error = NULL;

	root = g_dir_make_tmp("menus-XXXXXX", &error);
	g_assert_no_error(error);

	static const char *const folders[][2] = {
		{"HOME", "home"},
		{"XDG_CONFIG_HOME", "home/config"},
		{"XDG_DATA_HOME", "home/data"},
		{"XDG_CONFIG_DIRS", "config"},
		{"XDG_DATA_DIRS", "data"},
	};
	for (gsize i = 0; i < G_N_ELEMENTS(folders); i++) {
		char *path = files_path(folders[i][1]);
		g_setenv(folders[i][0], path, TRUE);
		g_assert_cmpint(g_mkdir_with_parents(path, 0700), ==, 0);
		g_free(path);
	}

	g_test_init(argc, argv, NULL);
	g_assert_true(gnome_vfs_init());
}

static void
remove_tree(GFile *file)
{
	GFileEnumerator *children = g_file_enumerate_children(file, G_FILE_ATTRIBUTE_STANDARD_NAME,
		G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS, NULL, NULL);
	GFile *child;
	while (children && g_file_enumerator_iterate(children, NULL, &child, NULL, NULL) && child)
		remove_tree(child);
	g_clear_object(&children);
	g_file_delete(file, NULL, NULL);
}

int
files_run_tests(void)
{
	int result = g_test_run();
	gnome_vfs_shutdown();

	GFile *folder = g_file_new_for_path(root);
	remove_tree(folder);
	g_object_unref(folder);
	g_free(root);
	return result;
}

char *
files_path(const char *path)
{
	return g_build_filename(root, path, NULL);
}

void
files_write(const char *path, const char *text)
{
	GError *error = NULL;
	char *full = files_path(path);
	char *folder = g_path_get_dirname(full);

	g_assert_cmpint(g_mkdir_with_parents(folder, 0700), ==, 0);
	g_file_set_contents(full, text, -1, &error);
	g_assert_no_error(error);
	g_free(folder);
	g_free(full);
}

void
files_remove(const char *path)
{
	char *full = files_path(path);
	GFile *file = g_file_new_for_path(full);
	remove_tree(file);
	g_object_unref(file);
	g_free(full);
}

void
files_write_app(const char *path, const char *name, const char *categories)
{
	char *text = g_strdup_printf("[Desktop Entry]\nType=Application\nName=%s\nExec=true\nCategories=%s\n", name, categories);
	files_write(path, text);
	g_free(text);
}

void
files_write_menu(const char *path, const char *elements)
{
	char *text = g_strdup_printf("<Menu><Name>Top</Name><AppDir>apps</AppDir><DirectoryDir>directories</DirectoryDir>%s</Menu>",
		elements);
	files_write(path, text);
	g_free(text);
}

MenuTree *
files_tree(const char *path)
{
	char *full = files_path(path);
	MenuTree *tree = menu_tree_lookup(full);
	g_free(full);
	return tree;
}

static void
append_menus(MenuTreeDirectory *directory, GString *menus)
{
	char *path = menu_tree_directory_make_path(directory, NULL);
	g_string_append(menus, path);
	g_free(path);

	GSList *entries = menu_tree_directory_get_entries(directory);
	for (GSList *l = entries; l; l = l->next)
		g_string_append_printf(menus, " %s", menu_tree_entry_get_desktop_file_id(l->data));
	g_string_append_c(menus, '\n');
	g_slist_free_full(entries, (GDestroyNotify)menu_tree_entry_unref);

	GSList *subdirs = menu_tree_directory_get_subdirs(directory);
	for (GSList *l = subdirs; l; l = l->next)
		append_menus(l->data, menus);
	g_slist_free_full(subdirs, (GDestroyNotify)menu_tree_directory_unref);
}

char *
files_list_menus(MenuTree *tree)
{
	GString *menus = g_string_new(NULL);
	MenuTreeDirectory *top = menu_tree_get_root_directory(tree);
	if (top) {
		append_menus(top, menus);
		menu_tree_directory_unref(top);
	}
	return g_string_free(menus, FALSE);
}
