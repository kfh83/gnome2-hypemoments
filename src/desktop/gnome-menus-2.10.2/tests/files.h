/* Menu and application files in a temporary folder, which also holds the XDG folders of the test. */
#ifndef FILES_H
#define FILES_H

#include <glib.h>
#include <menu-tree.h>

/* Comes before everything else. The paths below are relative to the temporary folder. */
void files_start(int *argc, char ***argv);
/* Runs the tests and removes the folder. */
int files_run_tests(void);

char *files_path(const char *path);
void files_write(const char *path, const char *text);
void files_remove(const char *path);

void files_write_app(const char *path, const char *name, const char *categories);
/* A menu file whose top menu is named Top and reads the applications in "apps" next to it. */
void files_write_menu(const char *path, const char *elements);

/* The tree of a menu file. The caller owns a reference. */
MenuTree *files_tree(const char *path);
/* A line for each menu with its path and the ids of its entries in the order of their names. */
char *files_list_menus(MenuTree *tree);

/* Checks the menus of a file. */
#define files_assert_menus(path, expected) \
	G_STMT_START { \
		MenuTree *files_menus_tree = files_tree(path); \
		char *files_menus = files_list_menus(files_menus_tree); \
		g_assert_cmpstr(files_menus, ==, expected); \
		g_free(files_menus); \
		menu_tree_unref(files_menus_tree); \
	} G_STMT_END

#endif
