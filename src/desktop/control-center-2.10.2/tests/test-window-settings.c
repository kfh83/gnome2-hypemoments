/* Tests for libgnome-window-settings and the libmetacity.so WM settings module */

#include <config.h>

#include <string.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <X11/Xatom.h>
#include <gconf/gconf-client.h>
#include <glib/gstdio.h>
#include <libgnome/libgnome.h>
#include <libgnomeui/libgnomeui.h>
#include <libgnomevfs/gnome-vfs.h>

#include "libwindow-settings/gnome-window-manager.h"
#include "libwindow-settings/gnome-wm-manager.h"

static char *metacity_module_path;
static char *fake_home;

static void
on_settings_changed (GnomeWindowManager *wm, gboolean *changed)
{
	*changed = TRUE;
}

static void
test_metacity_module (void)
{
	g_autofree char *desktop_path = g_build_filename (fake_home, "metacity-test.desktop", NULL);
	g_autofree char *content = NULL;
	g_autoptr (GError) err = NULL;
	GnomeDesktopItem *ditem;
	GObject *wm_obj;
	GnomeWindowManager *wm;
	GnomeWMSettings set, got;
	const GnomeWMDoubleClickAction *actions = NULL;
	int n_actions = 0;
	char *user_folder;
	gboolean changed = FALSE;

	content = g_strdup_printf (
		"[Desktop Entry]\n"
		"Encoding=UTF-8\n"
		"Name=Metacity\n"
		"Exec=metacity\n"
		"X-GNOME-WMSettingsModule=%s\n"
		"X-GNOME-WMName=Metacity\n",
		metacity_module_path);
	g_assert_true (g_file_set_contents (desktop_path, content, -1, &err));
	g_assert_no_error (err);

	ditem = gnome_desktop_item_new_from_file (desktop_path, 0, &err);
	g_assert_no_error (err);
	g_assert_nonnull (ditem);

	wm_obj = gnome_window_manager_new (ditem);
	g_assert_nonnull (wm_obj);
	wm = GNOME_WINDOW_MANAGER (wm_obj);
	g_assert_cmpstr (gnome_window_manager_get_name (wm), ==, "Metacity");

	g_signal_connect (wm, "settings_changed", G_CALLBACK (on_settings_changed), &changed);

	memset (&set, 0, sizeof (set));
	set.flags = GNOME_WM_SETTING_FONT |
		GNOME_WM_SETTING_MOUSE_FOCUS |
		GNOME_WM_SETTING_AUTORAISE |
		GNOME_WM_SETTING_AUTORAISE_DELAY |
		GNOME_WM_SETTING_MOUSE_MOVE_MODIFIER |
		GNOME_WM_SETTING_THEME |
		GNOME_WM_SETTING_DOUBLE_CLICK_ACTION;
	set.font = "Sans Bold 11";
	set.focus_follows_mouse = TRUE;
	set.autoraise = TRUE;
	set.autoraise_delay = 350;
	set.mouse_move_modifier = "Super";
	set.theme = "Simple";
	set.double_click_action = 1;
	gnome_window_manager_change_settings (wm, &set);

	while (g_main_context_pending (NULL))
		g_main_context_iteration (NULL, FALSE);
	g_assert_true (changed);

	memset (&got, 0, sizeof (got));
	got.flags = set.flags;
	gnome_window_manager_get_settings (wm, &got);
	g_assert_cmpstr (got.font, ==, "Sans Bold 11");
	g_assert_true (got.focus_follows_mouse);
	g_assert_true (got.autoraise);
	g_assert_cmpint (got.autoraise_delay, ==, 350);
	g_assert_cmpstr (got.mouse_move_modifier, ==, "Super");
	g_assert_cmpstr (got.theme, ==, "Simple");
	g_assert_cmpint (got.double_click_action, ==, 1);

	gnome_window_manager_get_double_click_actions (wm, &actions, &n_actions);
	g_assert_nonnull (actions);
	g_assert_cmpint (n_actions, >=, 2);

	user_folder = gnome_window_manager_get_user_theme_folder (wm);
	g_assert_nonnull (user_folder);
	g_free (user_folder);

	g_object_unref (wm_obj);
	gnome_desktop_item_unref (ditem);
}

/* Sets _NET_SUPPORTING_WM_CHECK + _NET_WM_NAME on the Xvfb root window so
 * gdk_x11_screen_get_window_manager_name() reports our test WM name. */
static Window
publish_fake_wm_name (Display *dpy, const char *name)
{
	Window root = DefaultRootWindow (dpy);
	Window check = XCreateSimpleWindow (dpy, root, -10, -10, 1, 1, 0, 0, 0);
	Atom supporting = XInternAtom (dpy, "_NET_SUPPORTING_WM_CHECK", False);
	Atom wm_name = XInternAtom (dpy, "_NET_WM_NAME", False);
	Atom utf8 = XInternAtom (dpy, "UTF8_STRING", False);

	XChangeProperty (dpy, check, supporting, XA_WINDOW, 32, PropModeReplace,
	                 (unsigned char *) &check, 1);
	XChangeProperty (dpy, check, wm_name, utf8, 8, PropModeReplace,
	                 (const unsigned char *) name, strlen (name));
	XChangeProperty (dpy, root, supporting, XA_WINDOW, 32, PropModeReplace,
	                 (unsigned char *) &check, 1);
	XSync (dpy, False);
	return check;
}

static void
test_wm_manager_user_load (void)
{
	g_autofree char *wm_dir = g_build_filename (fake_home, ".gnome2", "wm-properties", NULL);
	g_autofree char *desktop_path = g_build_filename (wm_dir, "TestUserWM.desktop", NULL);
	g_autofree char *content = NULL;
	g_autoptr (GError) err = NULL;
	Display *dpy = GDK_DISPLAY_XDISPLAY (gdk_display_get_default ());
	Window check;
	GnomeWindowManager *wm;

	/* wm_load() must pass flags=0 rather than GNOME_DESKTOP_ITEM_TYPE_APPLICATION (== 2,
	 * which equals GNOME_DESKTOP_ITEM_LOAD_NO_TRANSLATIONS and strips localized strings). */
	g_assert_cmpint (g_mkdir_with_parents (wm_dir, 0755), ==, 0);
	content = g_strdup_printf (
		"[Desktop Entry]\n"
		"Encoding=UTF-8\n"
		"Type=Application\n"
		"Name=TestUserWM\n"
		"Name[fr]=GestionnaireTest\n"
		"Exec=metacity\n"
		"X-GNOME-WMSettingsModule=%s\n"
		"X-GNOME-WMName=TestUserWM\n",
		metacity_module_path);
	g_assert_true (g_file_set_contents (desktop_path, content, -1, &err));
	g_assert_no_error (err);

	check = publish_fake_wm_name (dpy, "TestUserWM");
	gnome_wm_manager_init ();
	wm = gnome_wm_manager_get_current (gdk_screen_get_default ());
	g_assert_nonnull (wm);
	g_assert_cmpstr (gnome_window_manager_get_name (wm), ==, "TestUserWM");
	{
		GnomeDesktopItem *wm_ditem = gnome_window_manager_get_ditem (wm);
		g_assert_nonnull (wm_ditem);
		g_assert_cmpstr (
			gnome_desktop_item_get_localestring_lang (wm_ditem, GNOME_DESKTOP_ITEM_NAME, "fr"),
			==, "GestionnaireTest");
		gnome_desktop_item_unref (wm_ditem);
	}
	g_object_unref (wm);

	XDestroyWindow (dpy, check);
	XSync (dpy, False);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 2);
	g_assert_nonnull (folder);
	metacity_module_path = g_canonicalize_filename (argv[1], NULL);

	fake_home = g_build_filename (folder, "home", NULL);
	g_assert_cmpint (g_mkdir_with_parents (fake_home, 0755), ==, 0);
	g_setenv ("HOME", fake_home, TRUE);

	gnome_program_init ("test-window-settings", VERSION, LIBGNOMEUI_MODULE,
	                    argc, argv, GNOME_CLIENT_PARAM_SM_CONNECT, FALSE, NULL);
	g_assert_true (gnome_vfs_init ());

	g_test_add_func ("/window-settings/metacity-module", test_metacity_module);
	g_test_add_func ("/window-settings/wm-manager-user-load", test_wm_manager_user_load);
	status = g_test_run ();

	gnome_vfs_shutdown ();
	g_free (metacity_module_path);
	g_free (fake_home);
	return status;
}
