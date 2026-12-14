#include "files.h"

#define ALL "<Include><All/></Include>"

static void
count(MenuTree *tree, gpointer calls)
{
	(*(guint *)calls)++;
}

static gboolean
stop(gpointer expired)
{
	*(gboolean *)expired = TRUE;
	return G_SOURCE_CONTINUE;
}

/* Waits until the menus are as expected. The monitors report a change after a moment. */
static void
wait_for_menus(MenuTree *tree, const char *expected)
{
	gboolean expired = FALSE;
	guint timeout = g_timeout_add_seconds(3, stop, &expired);
	char *menus = files_list_menus(tree);
	while (g_strcmp0(menus, expected) != 0 && !expired) {
		g_main_context_iteration(NULL, TRUE);
		g_free(menus);
		menus = files_list_menus(tree);
	}
	g_assert_cmpstr(menus, ==, expected);
	g_free(menus);
	g_source_remove(timeout);
}

static void
test_applications(void)
{
	guint calls = 0;
	files_write_app("apps/apps/a.desktop", "A", "Game;");
	files_write_menu("apps/test.menu", ALL);
	MenuTree *tree = files_tree("apps/test.menu");
	menu_tree_add_monitor(tree, count, &calls);
	wait_for_menus(tree, "/ a.desktop\n");

	files_write_app("apps/apps/b.desktop", "B", "Game;");
	wait_for_menus(tree, "/ a.desktop b.desktop\n");
	files_remove("apps/apps/a.desktop");
	wait_for_menus(tree, "/ b.desktop\n");
	while (calls == 0)
		g_main_context_iteration(NULL, TRUE);

	menu_tree_remove_monitor(tree, count, &calls);
	menu_tree_unref(tree);
}

/* Both folders are application folders, so the inner one is in use when it goes. */
static void
test_folder(void)
{
	files_write_app("folder/apps/a.desktop", "A", "Game;");
	files_write_app("folder/apps/sub/b.desktop", "B", "Game;");
	files_write_menu("folder/test.menu", "<AppDir>apps/sub</AppDir>" ALL);
	MenuTree *tree = files_tree("folder/test.menu");
	wait_for_menus(tree, "/ a.desktop b.desktop sub-b.desktop\n");

	files_remove("folder/apps/sub");
	wait_for_menus(tree, "/ a.desktop\n");
	files_write_app("folder/apps/sub/c.desktop", "C", "Game;");
	/* The folder may be there before its file. */
	wait_for_menus(tree, "/ a.desktop c.desktop sub-c.desktop\n");
	menu_tree_unref(tree);
}

static void
test_menu_file(void)
{
	files_write_app("file/apps/a.desktop", "A", "Game;");
	files_write_menu("file/test.menu", ALL);
	MenuTree *tree = files_tree("file/test.menu");
	wait_for_menus(tree, "/ a.desktop\n");

	files_remove("file/test.menu");
	wait_for_menus(tree, "");
	/* The same tree while the file is missing */
	MenuTree *again = files_tree("file/test.menu");
	g_assert_true(again == tree);
	menu_tree_unref(again);

	files_write_menu("file/test.menu", "<Menu><Name>New</Name>" ALL "</Menu>");
	wait_for_menus(tree, "/\n/New/ a.desktop\n");
	menu_tree_unref(tree);
}

static void
test_merged_file(void)
{
	files_write_app("merged/apps/a.desktop", "A", "Game;");
	files_write("merged/other.menu", "<Menu><Name>Broken");
	files_write_menu("merged/test.menu", "<MergeFile>other.menu</MergeFile>");
	MenuTree *tree = files_tree("merged/test.menu");
	wait_for_menus(tree, "/\n");

	files_write("merged/other.menu", "<Menu><Name>Whole</Name>" ALL "</Menu>");
	wait_for_menus(tree, "/ a.desktop\n");
	menu_tree_unref(tree);
}

static void
quit(MenuTree *tree, gpointer loop)
{
	g_main_loop_quit(loop);
}

/* One new file is one change, however many menus look at its folder. */
static void
test_single_call(void)
{
	guint calls = 0;
	files_write_app("single/apps/a.desktop", "A", "Game;");
	files_write_menu("single/test.menu",
		"<Menu><Name>B</Name>" ALL "</Menu><Menu><Name>C</Name>" ALL "</Menu><Menu><Name>D</Name>" ALL "</Menu>");
	MenuTree *tree = files_tree("single/test.menu");
	char *menus = files_list_menus(tree);
	g_free(menus);

	GMainLoop *loop = g_main_loop_new(NULL, FALSE);
	menu_tree_add_monitor(tree, count, &calls);
	menu_tree_add_monitor(tree, quit, loop);
	files_remove("single/apps/a.desktop");
	g_main_loop_run(loop);
	while (g_main_context_iteration(NULL, FALSE))
		;
	g_assert_cmpuint(calls, ==, 1);

	menu_tree_remove_monitor(tree, count, &calls);
	menu_tree_remove_monitor(tree, quit, loop);
	g_main_loop_unref(loop);
	menu_tree_unref(tree);
}

typedef struct {
	MenuTree *tree;
	gboolean called;
} Owner;

static void
let_go(MenuTree *tree, gpointer data)
{
	Owner *owner = data;
	owner->called = TRUE;
	g_free(files_list_menus(tree));
	menu_tree_remove_monitor(tree, count, &owner->called);
	menu_tree_unref(owner->tree);
}

/* A callback may remove other monitors and give up the tree. */
static void
test_let_go(void)
{
	files_write_app("go/apps/a.desktop", "A", "Game;");
	files_write_menu("go/test.menu", "<Menu><Name>B</Name>" ALL "</Menu><Menu><Name>C</Name>" ALL "</Menu>");
	Owner owner = {files_tree("go/test.menu"), FALSE};
	g_free(files_list_menus(owner.tree));
	menu_tree_add_monitor(owner.tree, let_go, &owner);
	menu_tree_add_monitor(owner.tree, count, &owner.called);
	files_remove("go/apps/a.desktop");
	while (!owner.called)
		g_main_context_iteration(NULL, TRUE);
}

int
main(int argc, char **argv)
{
	files_start(&argc, &argv);
	g_test_add_func("/changes/applications", test_applications);
	g_test_add_func("/changes/folder", test_folder);
	g_test_add_func("/changes/menu-file", test_menu_file);
	g_test_add_func("/changes/merged-file", test_merged_file);
	g_test_add_func("/changes/single-call", test_single_call);
	g_test_add_func("/changes/let-go", test_let_go);
	return files_run_tests();
}
