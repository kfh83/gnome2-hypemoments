#include "desktop.h"

static WnckScreen *screen;
static GtkWidget *selector;
static GtkWidget *menu;

static void
open_menu(void)
{
	selector = g_object_ref_sink(wnck_selector_new(screen));
	menu = gtk_menu_item_get_submenu(GTK_MENU_ITEM(GTK_MENU_SHELL(selector)->children->data));
	gtk_widget_show(menu);
}

static void
close_menu(void)
{
	gtk_widget_destroy(selector);
	g_object_unref(selector);
	desktop_clear();
}

static GtkWidget *
first_item(void)
{
	return GTK_MENU_SHELL(menu)->children->data;
}

static const char *
first_text(void)
{
	return gtk_label_get_text(GTK_LABEL(GTK_BIN(first_item())->child));
}

static void
test_markup(void)
{
	Window x = desktop_add_window("Salt & <Pepper>", "Cook");
	desktop_settle();
	open_menu();
	g_assert_cmpstr(first_text(), ==, "Salt & <Pepper>");

	desktop_set_atoms(x, "_NET_WM_STATE", "_NET_WM_STATE_DEMANDS_ATTENTION", NULL);
	desktop_settle();
	g_assert_cmpstr(first_text(), ==, "Salt & <Pepper>");
	g_assert_true(gtk_label_get_use_markup(GTK_LABEL(GTK_BIN(first_item())->child)));
	close_menu();
}

static void
test_pinned(void)
{
	Window x = desktop_add_window("Everywhere", "Everywhere");
	desktop_set_cardinal(x, "_NET_WM_DESKTOP", 0xffffffff);
	desktop_settle();
	open_menu();
	desktop_got_request("_NET_ACTIVE_WINDOW");
	g_test_expect_message("Wnck", G_LOG_LEVEL_WARNING, "Received a timestamp of 0*");
	gtk_menu_item_activate(GTK_MENU_ITEM(first_item()));
	g_test_assert_expected_messages();
	g_assert_true(desktop_got_request("_NET_ACTIVE_WINDOW"));
	close_menu();
}

static void
test_no_windows(void)
{
	open_menu();
	g_assert_cmpstr(first_text(), ==, "No Windows Open");
	g_assert_false(GTK_WIDGET_SENSITIVE(first_item()));
	close_menu();
}

int
main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	screen = desktop_start(&argc, &argv);
	g_test_add_func("/selector/markup", test_markup);
	g_test_add_func("/selector/pinned", test_pinned);
	g_test_add_func("/selector/no-windows", test_no_windows);
	return g_test_run();
}
