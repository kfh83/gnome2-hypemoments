/* Unit tests for gnome-settings-daemon modules and their bug fixes */

#include <config.h>

#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <gconf/gconf-client.h>
#include <libgnomevfs/gnome-vfs.h>

#include "gnome-settings-daemon.h"
#include "gnome-settings-font.h"
#include "gnome-settings-mouse.h"
#include "gnome-settings-typing-break.h"
#include "gnome-settings-default-editor.h"
#include "gnome-settings-keybindings.h"
#include "gnome-settings-screensaver.h"
#include "gnome-settings-gtk1theme.h"
#include "gnome-settings-accessibility-keyboard.h"
#include "gnome-settings-xsettings.h"
#include "gnome-settings-xrdb.h"
#include "gnome-settings-xmodmap.h"
#include "xsettings-manager.h"
#include "wait.h"

/* Minimal daemon-side globals & stubs expected by the modules under test. */
typedef struct {
	char *dir;
	KeyCallbackFunc func;
} RegCb;

static GSList *reg_cbs = NULL;
XSettingsManager **managers = NULL;
static GtkWidget *invisible_widget = NULL;

void
gnome_settings_daemon_register_callback (const char *dir, KeyCallbackFunc func)
{
	RegCb *cb = g_new0 (RegCb, 1);
	cb->dir = g_strdup (dir);
	cb->func = func;
	reg_cbs = g_slist_prepend (reg_cbs, cb);
}

GtkWidget *
gnome_settings_daemon_get_invisible (void)
{
	if (invisible_widget == NULL)
		invisible_widget = gtk_invisible_new ();
	return invisible_widget;
}

void
gnome_settings_daemon_spawn_with_input (char **argv, const char *input)
{
	/* No-op in unit tests so xrdb/mkfontdir don't pollute the X server. */
}

static void
fire_callbacks_for (const char *key, GConfValue *val)
{
	GConfEntry *entry = gconf_entry_new_nocopy (g_strdup (key), val ? gconf_value_copy (val) : NULL);
	GSList *l;

	for (l = reg_cbs; l != NULL; l = l->next) {
		RegCb *cb = l->data;
		if (strncmp (cb->dir, key, strlen (cb->dir)) == 0)
			cb->func (entry);
	}
	gconf_entry_unref (entry);
}

static gboolean
file_exists (gpointer path)
{
	return g_file_test ((const char *) path, G_FILE_TEST_EXISTS);
}

static char *fake_home;
static char *fake_bin;
static char *fake_datadir;
static char *default_editor_schema;
static char *gconftool_bin;

static void
test_font_cursor_symlink_uaf (void)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *src_pcf = g_build_filename (fake_home, "cursor-test.pcf", NULL);
	g_autofree char *dst_link = g_build_filename (fake_home, ".gnome2", "share", "cursor-fonts", "cursor-test.pcf", NULL);
	g_autoptr (GError) err = NULL;

	g_assert_true (g_file_set_contents (src_pcf, "dummy-pcf", -1, &err));
	g_assert_no_error (err);

	gconf_client_set_string (client, "/desktop/gnome/peripherals/mouse/cursor_font", src_pcf, NULL);

	/* First call creates ~/.gnome2/share/cursor-fonts/cursor-test.pcf symlink. */
	gnome_settings_font_init (client);
	g_assert_true (g_file_test (dst_link, G_FILE_TEST_IS_SYMLINK));

	/* Second call unlinks existing symlinks in cursor-fonts.
	 * Previously g_free(link_name) ran before unlink(link_name) -> heap UAF under ASan
	 * and failed to unlink the old symlink when cleared. */
	gconf_client_unset (client, "/desktop/gnome/peripherals/mouse/cursor_font", NULL);
	gnome_settings_font_init (client);
	g_assert_false (g_file_test (dst_link, G_FILE_TEST_IS_SYMLINK));
	g_assert_false (g_file_test (dst_link, G_FILE_TEST_EXISTS));

	g_object_unref (client);
}

static void
test_xrdb_error_reset (void)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *xres = g_build_filename (fake_home, ".Xresources", NULL);
	g_autofree char *xdef = g_build_filename (fake_home, ".Xdefaults", NULL);
	g_autoptr (GError) err = NULL;

	/* Create an unreadable .Xresources and readable .Xdefaults so append_xresource_file()
	 * hits the error branch on .Xresources and must clear *error = NULL (previously it set
	 * local error = NULL, leaving a dangling freed GError* in apply_settings()). */
	g_assert_true (g_file_set_contents (xres, "a: b\n", -1, &err));
	g_assert_no_error (err);
	g_assert_cmpint (g_chmod (xres, 0000), ==, 0);
	g_assert_true (g_file_set_contents (xdef, "c: d\n", -1, &err));
	g_assert_no_error (err);

	/* gnome_settings_xrdb_init() calls gtk_widget_ensure_style() (1st apply) and
	 * gnome_settings_xrdb_load() calls style_set_cb() directly (2nd apply). */
	g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*Xresources*");
	g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*Xresources*");
	gnome_settings_xrdb_init (client);
	gnome_settings_xrdb_load (client);
	while (gtk_events_pending ())
		gtk_main_iteration ();
	g_test_assert_expected_messages ();

	g_chmod (xres, 0644);
	g_remove (xres);
	g_remove (xdef);
	g_object_unref (client);
}

static void
test_xmodmap_no_shell_injection (void)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *script = g_build_filename (fake_bin, "xmodmap", NULL);
	g_autofree char *out_file = g_build_filename (fake_home, "xmodmap.out", NULL);
	g_autofree char *pwned_file = g_build_filename (fake_home, "pwned.marker", NULL);
	g_autofree char *evil_name = g_strdup_printf ("foo; touch %s; #.modmap", pwned_file);
	g_autofree char *body = g_strdup_printf ("#!/bin/sh\nprintf '%%s\\n' \"$1\" > '%s'\n", out_file);
	g_autofree char *contents = NULL;
	g_autofree char *expected = NULL;
	g_autoptr (GError) err = NULL;
	GSList *list = NULL;

	g_assert_cmpint (g_mkdir_with_parents (fake_bin, 0755), ==, 0);
	g_assert_true (g_file_set_contents (script, body, -1, &err));
	g_assert_no_error (err);
	g_assert_cmpint (g_chmod (script, 0755), ==, 0);

	g_remove (out_file);
	g_remove (pwned_file);

	list = g_slist_append (list, evil_name);
	gconf_client_set_list (client, "/desktop/gnome/peripherals/keyboard/general/update_handlers",
	                       GCONF_VALUE_STRING, list, NULL);
	g_slist_free (list);

	gnome_settings_load_modmap_files ();
	test_wait (file_exists, out_file);

	g_assert_false (g_file_test (pwned_file, G_FILE_TEST_EXISTS));
	g_assert_true (g_file_get_contents (out_file, &contents, NULL, &err));
	g_assert_no_error (err);
	expected = g_strdup_printf ("%s/%s\n", fake_home, evil_name);
	g_assert_cmpstr (contents, ==, expected);

	g_object_unref (client);
}

static void
test_screensaver_quiet_when_missing (void)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *saved_path = g_strdup (g_getenv ("PATH"));
	g_autofree char *empty_bin = g_build_filename (fake_home, "empty-bin", NULL);
	g_autofree char *xs_script = g_build_filename (fake_bin, "xscreensaver", NULL);
	g_autofree char *xs_out = g_build_filename (fake_home, "xscreensaver.out", NULL);
	g_autofree char *body = g_strdup_printf ("#!/bin/sh\nprintf '%%s\\n' \"$*\" > '%s'\n", xs_out);
	g_autofree char *contents = NULL;
	g_autoptr (GError) err = NULL;
	GList *before, *after, *l;
	int new_dialogs = 0;

	g_assert_cmpint (g_mkdir_with_parents (empty_bin, 0755), ==, 0);
	gconf_client_set_bool (client, "/apps/gnome_settings_daemon/screensaver/start_screensaver", TRUE, NULL);
	gconf_client_set_bool (client, "/apps/gnome_settings_daemon/screensaver/show_startup_errors", TRUE, NULL);

	/* When xscreensaver is not in PATH, load() must stay quiet and show no error dialog. */
	g_setenv ("PATH", empty_bin, TRUE);
	before = gtk_window_list_toplevels ();
	gnome_settings_screensaver_init (client);
	gnome_settings_screensaver_load (client);
	after = gtk_window_list_toplevels ();
	for (l = after; l != NULL; l = l->next) {
		if (GTK_IS_MESSAGE_DIALOG (l->data) && g_list_find (before, l->data) == NULL)
			new_dialogs++;
	}
	g_list_free (before);
	g_list_free (after);
	g_assert_cmpint (new_dialogs, ==, 0);

	/* When xscreensaver IS in PATH, load() spawns it with -nosplash. */
	g_assert_true (g_file_set_contents (xs_script, body, -1, &err));
	g_assert_no_error (err);
	g_assert_cmpint (g_chmod (xs_script, 0755), ==, 0);
	g_remove (xs_out);
	g_setenv ("PATH", fake_bin, TRUE);
	gnome_settings_screensaver_load (client);
	test_wait (file_exists, xs_out);
	g_assert_true (g_file_get_contents (xs_out, &contents, NULL, &err));
	g_assert_no_error (err);
	g_assert_cmpstr (contents, ==, "-nosplash\n");

	g_setenv ("PATH", saved_path, TRUE);
	g_object_unref (client);
}

static void
test_default_editor_schema_and_null_callbacks (void)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *out = NULL;
	g_autoptr (GError) err = NULL;
	int exit_status = 0;
	char *argv[] = {
		gconftool_bin, "--install-schema-file", default_editor_schema, NULL
	};

	/* Install the default_editor schema into the private test GConf and verify the
	 * schema applies to /apps/gnome_settings_daemon/default_editor/sync_text_types
	 * (previously mismatched as .../editor/sync_text_types). */
	g_assert_true (g_spawn_sync (NULL, argv, NULL, 0, NULL, NULL, &out, NULL, &exit_status, &err));
	g_assert_no_error (err);
	g_assert_cmpint (exit_status, ==, 0);

	/* Check schema entry directly so we prove default_editor matches the code's SYNC_CHANGES_KEY. */
	gconf_client_clear_cache (client);
	{
		GConfEntry *entry = gconf_client_get_entry (
			client, "/apps/gnome_settings_daemon/default_editor/sync_text_types", NULL, TRUE, NULL);
		g_assert_nonnull (entry);
		g_assert_cmpstr (gconf_entry_get_schema_name (entry), ==,
			"/schemas/apps/gnome_settings_daemon/default_editor/sync_text_types");
		gconf_entry_unref (entry);
	}

	/* Initialize modules and fire callbacks with NULL GConfValue (unset key) + short keybindings path. */
	gnome_settings_default_editor_init (client);
	gnome_settings_mouse_init (client);
	gnome_settings_typing_break_init (client);
	gnome_settings_keybindings_init (client);
	gnome_settings_gtk1_theme_init (client);
	gnome_settings_accessibility_keyboard_init (client);

	gnome_settings_default_editor_load (client);
	gnome_settings_mouse_load (client);
	gnome_settings_typing_break_load (client);
	gnome_settings_keybindings_load (client);
	gnome_settings_gtk1_theme_load (client);
	gnome_settings_accessibility_keyboard_load (client);
	/* Call a second time to verify initialized / has_filter guards. */
	gnome_settings_accessibility_keyboard_load (client);

	fire_callbacks_for ("/apps/gnome_settings_daemon/default_editor/sync_text_types", NULL);
	fire_callbacks_for ("/desktop/gnome/peripherals/mouse/left_handed", NULL);
	/* Verify libinput acceleration speed mapping and non-NULL mouse callbacks. */
	g_assert_cmpfloat_with_epsilon (gnome_settings_mouse_accel_to_libinput_speed (-1.0f), 0.0f, 1e-5);
	g_assert_cmpfloat_with_epsilon (gnome_settings_mouse_accel_to_libinput_speed (0.2f), -1.0f, 1e-5);
	g_assert_cmpfloat_with_epsilon (gnome_settings_mouse_accel_to_libinput_speed (1.0f), 0.0f, 1e-5);
	g_assert_cmpfloat_with_epsilon (gnome_settings_mouse_accel_to_libinput_speed (6.0f), 1.0f, 1e-5);
	{
		GConfValue *v = gconf_value_new (GCONF_VALUE_FLOAT);
		gconf_value_set_float (v, 3.5);
		fire_callbacks_for ("/desktop/gnome/peripherals/mouse/motion_acceleration", v);
		gconf_value_set_float (v, -1.0);
		fire_callbacks_for ("/desktop/gnome/peripherals/mouse/motion_acceleration", v);
		gconf_value_free (v);

		v = gconf_value_new (GCONF_VALUE_BOOL);
		gconf_value_set_bool (v, TRUE);
		fire_callbacks_for ("/desktop/gnome/peripherals/mouse/left_handed", v);
		gconf_value_set_bool (v, FALSE);
		fire_callbacks_for ("/desktop/gnome/peripherals/mouse/left_handed", v);
		gconf_value_free (v);
	}
	fire_callbacks_for ("/desktop/gnome/typing_break/enabled", NULL);
	/* Short path under keybindings root has < 5 split elements (previously read past g_strsplit array). */
	fire_callbacks_for ("/desktop/gnome/keybindings", NULL);
	g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*Key Binding (short) is incomplete*");
	fire_callbacks_for ("/desktop/gnome/keybindings/short", NULL);
	g_test_assert_expected_messages ();

	g_object_unref (client);
}

static void
test_xsettings_links_prefix_theme (void)
{
	GConfClient *client = gconf_client_get_default ();
	GdkDisplay *display = gdk_display_get_default ();
	GdkScreen *screen = gdk_display_get_screen (display, 0);
	g_autofree char *theme_gtkrc = g_build_filename (fake_datadir, "themes", "GsdTestTheme", "gtk-2.0", "gtkrc", NULL);
	g_autofree char *theme_dir = g_build_filename (fake_datadir, "themes", "GsdTestTheme", NULL);
	g_autofree char *home_link = g_build_filename (fake_home, ".themes", "GsdTestTheme", NULL);
	g_autofree char *dir = g_path_get_dirname (theme_gtkrc);
	g_autofree char *target = NULL;
	g_autoptr (GError) err = NULL;
	GConfValue *val;

	g_assert_cmpint (g_mkdir_with_parents (dir, 0755), ==, 0);
	g_assert_true (g_file_set_contents (theme_gtkrc, "# test\n", -1, &err));
	g_assert_no_error (err);

	managers = g_new0 (XSettingsManager *, 2);
	managers[0] = xsettings_manager_new (
		gdk_x11_display_get_xdisplay (display),
		gdk_screen_get_number (screen), NULL, NULL);
	g_assert_nonnull (managers[0]);

	gnome_settings_xsettings_init (client);
	gnome_settings_xsettings_load (client);

	val = gconf_value_new (GCONF_VALUE_STRING);
	gconf_value_set_string (val, "GsdTestTheme");
	fire_callbacks_for ("/desktop/gnome/interface/gtk_theme", val);
	gconf_value_free (val);

	g_assert_true (g_file_test (home_link, G_FILE_TEST_IS_SYMLINK));
	target = g_file_read_link (home_link, &err);
	g_assert_no_error (err);
	g_assert_cmpstr (target, ==, theme_dir);

	xsettings_manager_destroy (managers[0]);
	g_free (managers);
	managers = NULL;
	g_object_unref (client);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	const char *old_path = g_getenv ("PATH");
	g_autofree char *new_path = NULL;
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 3);
	g_assert_nonnull (folder);
	gconftool_bin = argv[1];
	default_editor_schema = argv[2];

	fake_home = g_build_filename (folder, "home", NULL);
	fake_bin = g_build_filename (folder, "bin", NULL);
	fake_datadir = g_build_filename (folder, "share", NULL);
	g_assert_cmpint (g_mkdir_with_parents (fake_home, 0755), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (fake_bin, 0755), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (fake_datadir, 0755), ==, 0);

	new_path = g_strconcat (fake_bin, ":", old_path ? old_path : "/usr/bin:/bin", NULL);
	g_setenv ("PATH", new_path, TRUE);
	g_setenv ("HOME", fake_home, TRUE);
	g_setenv ("TEST_GSD_DATADIR", fake_datadir, TRUE);

	gtk_init (&argc, &argv);
	g_assert_true (gnome_vfs_init ());

	g_test_add_func ("/gsd-modules/font-cursor-symlink-uaf", test_font_cursor_symlink_uaf);
	g_test_add_func ("/gsd-modules/xrdb-error-reset", test_xrdb_error_reset);
	g_test_add_func ("/gsd-modules/xmodmap-no-shell-injection", test_xmodmap_no_shell_injection);
	g_test_add_func ("/gsd-modules/screensaver-quiet-when-missing", test_screensaver_quiet_when_missing);
	g_test_add_func ("/gsd-modules/default-editor-schema-and-null-callbacks", test_default_editor_schema_and_null_callbacks);
	g_test_add_func ("/gsd-modules/xsettings-links-prefix-theme", test_xsettings_links_prefix_theme);
	status = g_test_run ();

	gnome_vfs_shutdown ();

	while (reg_cbs != NULL) {
		RegCb *cb = reg_cbs->data;
		g_free (cb->dir);
		g_free (cb);
		reg_cbs = g_slist_delete_link (reg_cbs, reg_cbs);
	}
	if (invisible_widget != NULL)
		gtk_widget_destroy (invisible_widget);
	g_free (fake_home);
	g_free (fake_bin);
	g_free (fake_datadir);
	return status;
}
