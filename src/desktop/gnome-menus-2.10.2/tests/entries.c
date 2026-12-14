#include "files.h"

static void
test_bad_files(void)
{
	files_write_app("bad/apps/good.desktop", "Good", "Game;");
	files_write("bad/apps/latin1.desktop", "[Desktop Entry]\nType=Application\nName=Caf\xe9\nExec=true\nCategories=Game;\n");
	files_write("bad/apps/link.desktop", "[Desktop Entry]\nType=Link\nName=Link\nURL=http://localhost/\nCategories=Game;\n");
	files_write("bad/apps/noexec.desktop", "[Desktop Entry]\nType=Application\nName=No Exec\nCategories=Game;\n");
	files_write("bad/apps/empty.desktop", "");
	files_write_menu("bad/test.menu", "<Include><Category>Game</Category></Include>");
	files_assert_menus("bad/test.menu", "/ good.desktop\n");
}

static void
test_hidden(void)
{
	files_write_app("hidden/apps/shown.desktop", "A", "Game;\nOnlyShowIn=GNOME;KDE;");
	files_write_app("hidden/apps/kde.desktop", "B", "Game;\nOnlyShowIn=KDE;");
	files_write_app("hidden/apps/not.desktop", "C", "Game;\nNotShowIn=GNOME;");
	files_write_app("hidden/apps/nodisplay.desktop", "D", "Game;\nNoDisplay=true");
	files_write_app("hidden/apps/try.desktop", "E", "Game;\nTryExec=no-such-program");
	files_write_app("hidden/apps/found.desktop", "F", "Game;\nTryExec=sh");
	files_write_menu("hidden/test.menu", "<Include><Category>Game</Category></Include>");
	files_assert_menus("hidden/test.menu", "/ shown.desktop found.desktop\n");
}

/* The folders of a legacy tree are menus, with the entries that have no categories. */
static void
test_legacy(void)
{
	files_write("legacy/old/Tools/a.desktop", "[Desktop Entry]\nType=Application\nName=A\nExec=true\n");
	files_write("legacy/old/Tools/Deep/b.desktop", "[Desktop Entry]\nType=Application\nName=B\nExec=true\n");
	files_write("legacy/old/Tools/.directory", "[Desktop Entry]\nType=Directory\nName=Old tools\n");
	files_write_menu("legacy/test.menu", "<LegacyDir prefix=\"old\">old</LegacyDir>"
		"<Menu><Name>All</Name><Include><Category>Legacy</Category></Include></Menu>");

	MenuTree *tree = files_tree("legacy/test.menu");
	char *menus = files_list_menus(tree);
	g_assert_cmpstr(menus, ==, "/\n/All/ old-a.desktop old-b.desktop\n/Tools/ old-a.desktop\n/Tools/Deep/ old-b.desktop\n");
	g_free(menus);

	MenuTreeDirectory *tools = menu_tree_get_directory_from_path(tree, "/Tools");
	g_assert_cmpstr(menu_tree_directory_get_name(tools), ==, "Old tools");
	menu_tree_directory_unref(tools);
	menu_tree_unref(tree);
}

static void
test_directory_path(void)
{
	files_write_app("path/apps/a.desktop", "A", "Game;");
	files_write("path/directories/sub/a.directory", "[Desktop Entry]\nType=Directory\nName=Named\n");
	files_write_menu("path/test.menu", "<Directory>/sub//a.directory</Directory><Include><All/></Include>");

	MenuTree *tree = files_tree("path/test.menu");
	MenuTreeDirectory *top = menu_tree_get_root_directory(tree);
	g_assert_cmpstr(menu_tree_directory_get_name(top), ==, "Named");
	menu_tree_directory_unref(top);
	menu_tree_unref(tree);
}

int
main(int argc, char **argv)
{
	files_start(&argc, &argv);
	g_test_add_func("/entries/bad-files", test_bad_files);
	g_test_add_func("/entries/hidden", test_hidden);
	g_test_add_func("/entries/legacy", test_legacy);
	g_test_add_func("/entries/directory-path", test_directory_path);
	return files_run_tests();
}
