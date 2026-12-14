#include "files.h"

#define GAMES "<Include><Category>Game</Category></Include>"

static void
test_comments(void)
{
	files_write_app("comments/apps/a.desktop", "A", "Game;");
	files_write_menu("comments/test.menu",
		"<Menu><Name>Ga<!-- split -->mes</Name>" GAMES "</Menu>"
		"<Move><!-- pair --><Old>Games</Old><!-- inside --><New>Play</New><Old>Play</Old><New>Fun</New></Move>");
	files_assert_menus("comments/test.menu", "/\n/Fun/ a.desktop\n");
}

static void
test_rules(void)
{
	files_write_app("rules/apps/a.desktop", "A", "Game;");
	files_write_app("rules/apps/b.desktop", "B", "Game;Education;");
	files_write_app("rules/apps/c.desktop", "C", "Network;");
	files_write_menu("rules/test.menu",
		"<Menu><Name>And</Name><Include><And><Category>Game</Category><Not><Category>Education</Category></Not></And></Include></Menu>"
		"<Menu><Name>Or</Name><Include><Or><Category>Network</Category><Category>Education</Category></Or></Include>"
		"<Exclude><Filename>b.desktop</Filename></Exclude></Menu>"
		"<Menu><Name>Rest</Name><OnlyUnallocated/><Include><All/></Include></Menu>"
		"<Menu><Name>Gone</Name><Include><All/></Include><Deleted/></Menu>");
	files_assert_menus("rules/test.menu", "/\n/And/ a.desktop\n/Or/ c.desktop\n");
}

/* Two menus with one name become one, and the rules of the second come after those of the first. */
static void
test_same_name(void)
{
	files_write_app("same/apps/a.desktop", "A", "Game;");
	files_write_app("same/apps/b.desktop", "B", "Game;");
	files_write_app("same/apps/c.desktop", "C", "Network;");
	files_write_menu("same/test.menu",
		"<Menu><Name>Games</Name>" GAMES "<Exclude><Filename>b.desktop</Filename></Exclude></Menu>"
		"<Menu><Name>Games</Name><Include><Filename>c.desktop</Filename></Include></Menu>");
	files_assert_menus("same/test.menu", "/\n/Games/ a.desktop c.desktop\n");
}

static void
test_move_order(void)
{
	files_write_app("order/apps/a.desktop", "A", "Game;");
	files_write_menu("order/test.menu",
		"<Menu><Name>One</Name>" GAMES "</Menu>"
		"<Move><Old>One</Old><New>Two</New></Move>"
		"<Move><Old>Two</Old><New>Three</New></Move>");
	files_assert_menus("order/test.menu", "/\n/Three/ a.desktop\n");
}

static void
test_move_nowhere(void)
{
	files_write_app("nowhere/apps/a.desktop", "A", "Game;");
	files_write_menu("nowhere/test.menu",
		"<Menu><Name>Games</Name>" GAMES "</Menu>"
		"<Move><Old>Games</Old><New>Games</New></Move>"
		"<Move><Old>Games</Old><New>Games/Inside</New></Move>"
		"<Move><Old>Games</Old><New>/Games2</New></Move>");
	files_assert_menus("nowhere/test.menu", "/\n/Games/ a.desktop\n");
}

/* A move in an inner menu can leave two menus with one name, whatever the menus after it do. */
static void
test_move_inside(void)
{
	files_write_app("inside/apps/a.desktop", "A", "Game;");
	files_write_app("inside/apps/b.desktop", "B", "Network;");
	files_write_menu("inside/test.menu",
		"<Menu><Name>First</Name>"
		"<Menu><Name>X</Name><Menu><Name>Same</Name>" GAMES "</Menu></Menu>"
		"<Menu><Name>Y</Name><Menu><Name>Same</Name><Include><Category>Network</Category></Include></Menu></Menu>"
		"<Move><Old>X</Old><New>Y</New></Move></Menu>"
		"<Menu><Name>Last</Name>" GAMES "</Menu>");
	files_assert_menus("inside/test.menu", "/\n/First/\n/First/Y/\n/First/Y/Same/ a.desktop b.desktop\n/Last/ a.desktop\n");
}

static void
test_merge(void)
{
	files_write_app("merge/apps/a.desktop", "A", "Game;");
	files_write_app("merge/apps/b.desktop", "B", "Network;");
	files_write("merge/other.menu", "<Menu><Name>Other</Name>" GAMES "</Menu>");
	files_write("merge/folder/extra.menu",
		"<Menu><Name>Extra</Name><Menu><Name>Net</Name><Include><Category>Network</Category></Include></Menu></Menu>");
	files_write_menu("merge/test.menu",
		"<Menu><Name>Sub</Name><MergeFile>other.menu</MergeFile><MergeFile>missing.menu</MergeFile></Menu>"
		"<MergeDir>folder</MergeDir>");
	files_assert_menus("merge/test.menu", "/\n/Net/ b.desktop\n/Sub/ a.desktop\n");
}

/* A menu file that merges itself, directly or through another one */
static void
test_merge_loop(void)
{
	files_write_app("loop/apps/a.desktop", "A", "Game;");
	files_write("loop/other.menu", "<Menu><Name>Other</Name><MergeFile>../loop/test.menu</MergeFile></Menu>");
	files_write_menu("loop/test.menu", "<MergeFile>test.menu</MergeFile><MergeFile>other.menu</MergeFile>" GAMES);
	g_test_expect_message(NULL, G_LOG_LEVEL_WARNING, "*loop/test.menu*in a loop*");
	g_test_expect_message(NULL, G_LOG_LEVEL_WARNING, "*loop/test.menu*in a loop*");
	files_assert_menus("loop/test.menu", "/ a.desktop\n");
	g_test_assert_expected_messages();
}

/* The library reads this folder once, so the tests that use it share its files. */
static void
write_system_apps(void)
{
	files_write_app("data/applications/a.desktop", "A", "Game;");
	files_write_app("data/applications/odd.desktop", "Odd", "X-Odd;");
	files_write_app("data/applications/saver.desktop", "Saver", "Screensaver;");
}

/* The menu file of the user takes in the one of the system. */
static void
test_parent(void)
{
	write_system_apps();
	files_write("config/menus/desk.menu", "<Menu><Name>System</Name><DefaultAppDirs/><DefaultMergeDirs/>" GAMES "</Menu>");
	files_write("config/menus/desk-merged/net.menu",
		"<Menu><Name>Any</Name><Menu><Name>All</Name><Include><All/></Include></Menu></Menu>");
	files_write("home/config/menus/desk.menu",
		"<Menu><Name>User</Name><MergeFile type=\"parent\">desk.menu</MergeFile></Menu>");

	MenuTree *tree = menu_tree_lookup("desk.menu");
	char *menus = files_list_menus(tree);
	g_assert_cmpstr(menus, ==, "/ a.desktop\n/All/ a.desktop odd.desktop saver.desktop\n");
	g_free(menus);
	menu_tree_unref(tree);
}

/* The menu file that gets installed, with an application that fits none of its menus */
static void
test_installed(void)
{
	write_system_apps();
	char *path = g_test_build_filename(G_TEST_DIST, "layout", "applications.menu", NULL);
	MenuTree *tree = menu_tree_lookup(path);
	char *menus = files_list_menus(tree);
	g_assert_cmpstr(menus, ==, "/\n/Games/ a.desktop\n/Other/ odd.desktop\n");
	g_free(menus);
	menu_tree_unref(tree);
	g_free(path);
}

int
main(int argc, char **argv)
{
	files_start(&argc, &argv);
	g_test_add_func("/layout/comments", test_comments);
	g_test_add_func("/layout/rules", test_rules);
	g_test_add_func("/layout/same-name", test_same_name);
	g_test_add_func("/layout/move-order", test_move_order);
	g_test_add_func("/layout/move-nowhere", test_move_nowhere);
	g_test_add_func("/layout/move-inside", test_move_inside);
	g_test_add_func("/layout/merge", test_merge);
	g_test_add_func("/layout/merge-loop", test_merge_loop);
	g_test_add_func("/layout/parent", test_parent);
	g_test_add_func("/layout/installed", test_installed);
	return files_run_tests();
}
