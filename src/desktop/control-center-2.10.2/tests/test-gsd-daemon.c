/* End-to-end test of gnome-settings-daemon: Bonobo awake(), XSETTINGS ownership, clean takeover exit */

#include <config.h>

#include <gio/gio.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <bonobo.h>
#include <bonobo-activation/bonobo-activation.h>

#include "GNOME_SettingsDaemon.h"
#include "xsettings-manager.h"
#include "wait.h"

static gboolean
xsettings_owned (gpointer data)
{
	Display *dpy = GDK_DISPLAY_XDISPLAY (gdk_display_get_default ());
	int screen_num = gdk_screen_get_number (gdk_screen_get_default ());
	return xsettings_manager_check_running (dpy, screen_num);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	g_autofree char *fake_home = NULL;
	g_autoptr (GError) err = NULL;
	g_autoptr (GSubprocess) proc = NULL;
	GSubprocessLauncher *launcher;
	Display *dpy;
	int screen_num;
	XSettingsManager *stealer;
	CORBA_Environment ev;
	CORBA_Object server = CORBA_OBJECT_NIL;
	CORBA_boolean awake_res;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 2);
	g_assert_nonnull (folder);

	fake_home = g_build_filename (folder, "home", NULL);
	g_assert_cmpint (g_mkdir_with_parents (fake_home, 0755), ==, 0);
	g_setenv ("HOME", fake_home, TRUE);
	g_setenv ("DBUS_SYSTEM_BUS_ADDRESS", "unix:path=/nonexistent", TRUE);
	g_setenv ("PULSE_SERVER", "unix:/nonexistent", TRUE);

	gtk_init (&argc, &argv);
	g_assert_true (bonobo_init (&argc, argv));

	dpy = GDK_DISPLAY_XDISPLAY (gdk_display_get_default ());
	screen_num = gdk_screen_get_number (gdk_screen_get_default ());
	g_assert_false (xsettings_manager_check_running (dpy, screen_num));

	launcher = g_subprocess_launcher_new (G_SUBPROCESS_FLAGS_NONE);
	g_subprocess_launcher_setenv (launcher, "HOME", fake_home, TRUE);
	g_subprocess_launcher_setenv (launcher, "DBUS_SYSTEM_BUS_ADDRESS", "unix:path=/nonexistent", TRUE);
	g_subprocess_launcher_setenv (launcher, "PULSE_SERVER", "unix:/nonexistent", TRUE);
	proc = g_subprocess_launcher_spawn (launcher, &err, argv[1], NULL);
	g_object_unref (launcher);
	g_assert_no_error (err);
	g_assert_nonnull (proc);

	/* Wait until gnome-settings-daemon owns the XSETTINGS selection on screen 0. */
	test_wait (xsettings_owned, NULL);

	/* Wait briefly and query OAFIID:GNOME_SettingsDaemon via bonobo-activation. */
	CORBA_exception_init (&ev);
	for (int attempt = 0; attempt < 50 && server == CORBA_OBJECT_NIL; attempt++) {
		server = bonobo_activation_activate_from_id ("OAFIID:GNOME_SettingsDaemon",
		                                             Bonobo_ACTIVATION_FLAG_EXISTING_ONLY,
		                                             NULL, &ev);
		if (BONOBO_EX (&ev)) {
			CORBA_exception_free (&ev);
			CORBA_exception_init (&ev);
		}
		if (server == CORBA_OBJECT_NIL)
			g_usleep (50000);
	}
	g_assert_true (server != CORBA_OBJECT_NIL);

	awake_res = GNOME_SettingsDaemon_awake (server, "test", &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_true (awake_res);
	CORBA_Object_release (server, &ev);
	CORBA_exception_free (&ev);

	/* Steal the XSETTINGS selection. This triggers terminate_cb() in gnome-settings-daemon
	 * (which previously dereferenced a dangling stack pointer &terminated), causing a clean
	 * exit with code 0. */
	stealer = xsettings_manager_new (dpy, screen_num, NULL, NULL);
	g_assert_nonnull (stealer);
	XSync (dpy, False);

	g_assert_true (g_subprocess_wait_check (proc, NULL, &err));
	g_assert_no_error (err);

	xsettings_manager_destroy (stealer);
	bonobo_debug_shutdown ();
	return 0;
}
