#include <string.h>
#include "session.h"
#include <gconf/gconf-client.h>
#include <libgnome/gnome-gconf.h>

#define SHORT "_File"
#define LONG "_A menu with a name that is a good deal longer than the name of the first menu, which nobody expected when menus were invented, but it must work all the same"

static GConfClient *client;
static int activated;

static void
item_cb (GtkWidget *item, gpointer data)
{
	activated += GPOINTER_TO_INT (data);
}

static GnomeUIInfo inner[] = {
	GNOMEUIINFO_ITEM_DATA ("_Item", "Hint", item_cb, GINT_TO_POINTER (3), NULL),
	GNOMEUIINFO_END
};
static GnomeUIInfo second[] = {
	GNOMEUIINFO_SUBTREE (LONG, inner),
	GNOMEUIINFO_END
};
static GnomeUIInfo first[] = {
	GNOMEUIINFO_ITEM_DATA ("_One", "Hint", item_cb, GINT_TO_POINTER (1), NULL),
	GNOMEUIINFO_END
};
static GnomeUIInfo menus[] = {
	GNOMEUIINFO_SUBTREE (SHORT, first),
	GNOMEUIINFO_SUBTREE (LONG, second),
	GNOMEUIINFO_END
};
static GnomeUIInfo toolbar[] = {
	GNOMEUIINFO_ITEM_STOCK ("One", "Hint", item_cb, GTK_STOCK_OPEN),
	GNOMEUIINFO_END
};

static const char *
title (GnomeUIInfo *info)
{
	return gtk_menu_get_title (GTK_MENU (gtk_menu_item_get_submenu (GTK_MENU_ITEM (info->widget))));
}

static GtkWidget *
app_new (void)
{
	GtkWidget *app = gnome_app_new ("test-menus", "App");

	gnome_app_create_menus (GNOME_APP (app), menus);
	return app;
}

static void
test_titles (void)
{
	GtkWidget *app;

	g_assert_true (gconf_client_set_bool (client, "/desktop/gnome/interface/menus_have_tearoff", TRUE, NULL));
	app = app_new ();
	g_assert_cmpstr (title (&menus[0]), ==, "App : File");
	g_assert_true (g_str_has_prefix (title (&menus[1]), "App : A menu with"));
	g_assert_true (g_str_has_suffix (title (&second[0]), "all the same"));
	g_assert_cmpuint (strlen (title (&second[0])), ==, strlen ("App : ") + 2 * strlen (&LONG[1]) + strlen (" : "));
	gtk_widget_destroy (app);
	g_assert_true (gconf_client_unset (client, "/desktop/gnome/interface/menus_have_tearoff", NULL));
}

static void
test_activate (void)
{
	GtkWidget *app = app_new ();

	gtk_menu_item_activate (GTK_MENU_ITEM (first[0].widget));
	gtk_menu_item_activate (GTK_MENU_ITEM (inner[0].widget));
	g_assert_cmpint (activated, ==, 4);
	gtk_widget_destroy (app);
}

/* The menu that is open now */
static GtkWidget *
open_menu (void)
{
	GtkWidget *menu = NULL;
	GList *windows = gtk_window_list_toplevels (), *l;

	for (l = windows; l; l = l->next) {
		GtkWidget *child = gtk_bin_get_child (GTK_BIN (l->data));

		if (GTK_IS_MENU (child) && gtk_widget_get_visible (l->data))
			menu = child;
	}
	g_list_free (windows);
	return menu;
}

/* A right click on the toolbar opens a menu with the styles of the toolbar. */
static void
test_toolbar_style (void)
{
	GtkWidget *app = app_new (), *item, *menu;
	g_autofree char *key = gnome_gconf_get_gnome_libs_settings_relative ("toolbar_style");
	g_autofree char *style = NULL;
	GdkEvent *event = gdk_event_new (GDK_BUTTON_PRESS);
	gboolean handled;
	GList *items;

	gnome_app_create_toolbar (GNOME_APP (app), toolbar);
	gtk_widget_show_all (app);
	run_pending ();

	item = gtk_widget_get_ancestor (toolbar[0].widget, BONOBO_TYPE_DOCK_ITEM);
	g_assert_nonnull (item);
	event->button.window = g_object_ref (item->window);
	event->button.button = 3;
	event->button.time = GDK_CURRENT_TIME;
	g_signal_emit_by_name (item, "button_press_event", event, &handled);
	gdk_event_free (event);

	menu = open_menu ();
	g_assert_nonnull (menu);
	g_assert_null (gconf_client_get_string (client, key, NULL));

	items = gtk_container_get_children (GTK_CONTAINER (menu));
	g_object_add_weak_pointer (G_OBJECT (menu), (gpointer *) &menu);
	gtk_menu_shell_activate_item (GTK_MENU_SHELL (menu), g_list_nth_data (items, 2), TRUE);
	g_list_free (items);
	run_pending ();
	style = gconf_client_get_string (client, key, NULL);
	g_assert_cmpstr (style, ==, "icons");
	g_assert_null (menu);

	gtk_widget_destroy (app);
}

/* Settings can lose their value while the program runs. */
static void
test_unset (void)
{
	static const char *keys[] = { "/desktop/gnome/interface/menus_have_tearoff", "/desktop/gnome/interface/menubar_detachable" };
	GtkWidget *app = app_new ();
	guint i;

	gtk_widget_show_all (app);
	for (i = 0; i < G_N_ELEMENTS (keys); i++) {
		g_assert_true (gconf_client_set_bool (client, keys[i], TRUE, NULL));
		run_pending ();
		g_assert_true (gconf_client_unset (client, keys[i], NULL));
		run_pending ();
	}
	g_assert_cmpuint (g_list_length (GTK_MENU_SHELL (gtk_menu_item_get_submenu (GTK_MENU_ITEM (menus[0].widget)))->children), ==, 1);
	gtk_widget_destroy (app);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("test-menus", argc, argv);

	client = gconf_client_get_default ();
	g_test_add_func ("/menus/titles", test_titles);
	g_test_add_func ("/menus/activate", test_activate);
	g_test_add_func ("/menus/toolbar-style", test_toolbar_style);
	g_test_add_func ("/menus/unset", test_unset);
	return end_session (program);
}
