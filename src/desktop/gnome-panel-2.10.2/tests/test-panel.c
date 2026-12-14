/* A panel with every applet of the package and one applet that isn't installed */
#include <glib/gstdio.h>
#include <string.h>
#include <gconf/gconf-client.h>
#include "launcher.h"
#include "panel-menu-items.h"
#include "panel-profile.h"
#include "session.h"

#define MISSING_APPLET "OAFIID:GNOME_MissingApplet"

static gboolean
has_objects (gconstpointer count)
{
	return g_slist_length (panel_applet_list_applets ()) >= GPOINTER_TO_UINT (count);
}

static gboolean
has_launcher (gconstpointer location)
{
	GConfClient *client = gconf_client_get_default ();
	GSList *ids = gconf_client_get_list (client, "/apps/panel/general/object_id_list", GCONF_VALUE_STRING, NULL);
	gboolean found = FALSE;

	for (GSList *l = ids; l; l = l->next) {
		g_autofree char *key = g_strdup_printf ("/apps/panel/objects/%s/launcher_location", (char *) l->data);
		g_autofree char *value = gconf_client_get_string (client, key, NULL);
		g_autofree char *file = value ? g_build_filename (g_get_home_dir (), ".gnome2", PANEL_LAUNCHERS_PATH, value, NULL) : NULL;
		g_autofree char *text = NULL;

		if (file && g_file_get_contents (file, &text, NULL, NULL) && strstr (text, location))
			found = TRUE;
	}
	g_slist_free_full (ids, g_free);
	g_object_unref (client);
	return found;
}

static void
test_start (void)
{
	PanelToplevel *panel = session_get_panel ();

	session_wait (has_objects, GUINT_TO_POINTER (1));
	g_assert_cmpint (panel_toplevel_get_orientation (panel), ==, PANEL_ORIENTATION_TOP);
	g_assert_nonnull (panel_applet_get_by_type (PANEL_OBJECT_MENU_BAR, gdk_screen_get_default ()));
}

static void
test_applets (void)
{
	static const char *ids[] = { "clock", "fish", "tray", "desktop", "windows", "workspaces", "window-menu" };

	session_wait (has_objects, GUINT_TO_POINTER (1 + G_N_ELEMENTS (ids)));
	for (gsize i = 0; i < G_N_ELEMENTS (ids); i++) {
		AppletInfo *info = panel_applet_get_by_id (ids[i]);

		g_assert_nonnull (info);
		g_assert_cmpint (info->type, ==, PANEL_OBJECT_BONOBO);
		g_assert_true (gtk_widget_get_mapped (info->widget));
	}
}

static gboolean
has_window (gconstpointer text)
{
	return session_find_window (text) != NULL;
}

static gboolean
has_no_window (gconstpointer text)
{
	return session_find_window (text) == NULL;
}

/* The panel offers to forget an applet that it can't load. */
static void
test_missing_applet (void)
{
	GConfClient *client = gconf_client_get_default ();
	GtkWidget *dialog;
	GSList *ids;

	session_wait (has_window, MISSING_APPLET);
	dialog = session_find_window (MISSING_APPLET);
	g_assert_true (gtk_window_activate_default (GTK_WINDOW (dialog)));
	session_wait (has_no_window, MISSING_APPLET);

	ids = gconf_client_get_list (client, "/apps/panel/general/applet_id_list", GCONF_VALUE_STRING, NULL);
	g_assert_cmpuint (g_slist_length (ids), ==, 7);
	g_assert_null (g_slist_find_custom (ids, "missing", (GCompareFunc) strcmp));
	g_slist_free_full (ids, g_free);
	g_object_unref (client);
}

static void
test_drop_link (void)
{
	session_drop (GTK_WIDGET (session_get_panel ()), "text/uri-list", "http://example.org/a%20page\r\n");
	session_wait (has_launcher, "URL=http://example.org/a%20page");
}

static void
test_drop_folder (void)
{
	g_autofree char *folder = g_build_filename (g_get_home_dir (), "A folder", NULL);
	g_autofree char *uri = g_filename_to_uri (folder, NULL, NULL);

	g_assert_cmpint (g_mkdir (folder, 0700), ==, 0);
	session_drop (GTK_WIDGET (session_get_panel ()), "application/x-panel-directory", uri);
	session_wait (has_launcher, "Name=A folder");
}

static void
test_places (void)
{
	g_autofree char *bookmarks = g_build_filename (g_get_home_dir (), ".gtk-bookmarks", NULL);
	g_autofree char *recent = g_build_filename (g_get_home_dir (), ".recently-used", NULL);
	GtkWidget *item, *menu;

	g_assert_true (g_file_set_contents (bookmarks, "http://example.org/ A bookmark\n", -1, NULL));
	g_assert_true (g_file_set_contents (recent,
		"<?xml version=\"1.0\"?><RecentFiles><RecentItem><URI>file:///etc/fstab</URI><Mime-Type>text/plain</Mime-Type>"
		"<Timestamp>1000</Timestamp></RecentItem></RecentFiles>", -1, NULL));

	item = g_object_ref_sink (panel_place_menu_item_new (TRUE));
	menu = gtk_menu_item_get_submenu (GTK_MENU_ITEM (item));
	g_assert_nonnull (session_find_widget (menu, GTK_TYPE_MENU_ITEM, "A bookmark"));
	item = session_find_widget (menu, GTK_TYPE_MENU_ITEM, "Recent Documents");
	g_assert_nonnull (item);
	menu = gtk_menu_item_get_submenu (GTK_MENU_ITEM (item));
	g_assert_nonnull (session_find_widget (menu, GTK_TYPE_MENU_ITEM, "fstab"));
}

static gboolean
has_height (gconstpointer height)
{
	return GTK_WIDGET (session_get_panel ())->allocation.height >= GPOINTER_TO_INT (height);
}

static void
test_size (void)
{
	panel_profile_set_toplevel_size (session_get_panel (), 80);
	session_wait (has_height, GINT_TO_POINTER (80));
}

static gboolean
has_orientation (gconstpointer orientation)
{
	GtkWidget *panel = GTK_WIDGET (session_get_panel ());

	return panel_toplevel_get_orientation (PANEL_TOPLEVEL (panel)) == GPOINTER_TO_UINT (orientation) &&
		panel->allocation.height > panel->allocation.width;
}

static void
test_orientation (void)
{
	panel_profile_set_toplevel_orientation (session_get_panel (), PANEL_ORIENTATION_LEFT);
	session_wait (has_orientation, GUINT_TO_POINTER (PANEL_ORIENTATION_LEFT));
}

int
main (int argc, char **argv)
{
	session_start (&argc, &argv, "failed to load applet " MISSING_APPLET);

	g_test_add_func ("/panel/start", test_start);
	g_test_add_func ("/panel/applets", test_applets);
	g_test_add_func ("/panel/missing-applet", test_missing_applet);
	g_test_add_func ("/panel/drop-link", test_drop_link);
	g_test_add_func ("/panel/drop-folder", test_drop_folder);
	g_test_add_func ("/panel/places", test_places);
	g_test_add_func ("/panel/size", test_size);
	g_test_add_func ("/panel/orientation", test_orientation);
	return session_run ();
}
