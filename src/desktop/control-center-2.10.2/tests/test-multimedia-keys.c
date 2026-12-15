/* Tests for multimedia-keys: logind Suspend, xset fallback, NULL command & URL substitution */

#include <config.h>
#include <glib/gstdio.h>

#include "fake-logind.h"
#include "wait.h"

/* Include the module directly to exercise its static action helpers without changing ABI. */
#include "../gnome-settings-daemon/gnome-settings-multimedia-keys.c"

static char *fake_bin;
static char *xset_log;

static gboolean
file_exists (gpointer path)
{
	return g_file_test ((const char *) path, G_FILE_TEST_EXISTS);
}

static void
write_fake_xset (void)
{
	g_autofree char *script = g_build_filename (fake_bin, "xset", NULL);
	g_autofree char *body = g_strdup_printf (
		"#!/bin/sh\n"
		"printf '%%s\\n' \"$*\" > '%s'\n",
		xset_log);
	g_autoptr (GError) err = NULL;

	g_assert_cmpint (g_mkdir_with_parents (fake_bin, 0755), ==, 0);
	g_assert_true (g_file_set_contents (script, body, -1, &err));
	g_assert_no_error (err);
	g_assert_cmpint (g_chmod (script, 0755), ==, 0);
}

static void
test_sleep_logind (void)
{
	FakeLogind logind = { .can_suspend = "yes" };

	g_remove (xset_log);
	fake_logind_start (&logind);

	do_sleep_action ("xset dpms force off");

	g_assert_true (logind.suspend_called);
	g_assert_false (logind.interactive);
	g_assert_false (g_file_test (xset_log, G_FILE_TEST_EXISTS));

	fake_logind_leave ();
	fake_logind_stop ();
}

static void
test_sleep_fallback (void)
{
	FakeLogind logind = { .can_suspend = "no" };
	g_autofree char *contents = NULL;
	g_autoptr (GError) err = NULL;

	g_remove (xset_log);
	fake_logind_start (&logind);

	do_sleep_action ("xset dpms force off");

	g_assert_false (logind.suspend_called);
	test_wait (file_exists, xset_log);
	g_assert_true (g_file_get_contents (xset_log, &contents, NULL, &err));
	g_assert_no_error (err);
	g_assert_cmpstr (contents, ==, "dpms force off\n");

	fake_logind_leave ();
	fake_logind_stop ();
}

static void
test_url_handlers_and_substitute (void)
{
	Acme acme = { 0 };
	GConfClient *client = gconf_client_get_default ();
	char *res;

	acme.conf_client = client;

	/* Ensure URL handler keys are unset so gconf_client_get_string() returns NULL.
	 * Previously do_mail_action/do_www_action checked (string == NULL && strcmp(string, "") == 0)
	 * which dereferenced NULL inside strcmp(). */
	gconf_client_unset (client, "/desktop/gnome/url-handlers/mailto/command", NULL);
	gconf_client_unset (client, "/desktop/gnome/url-handlers/http/command", NULL);
	gconf_client_unset (client, "/desktop/gnome/url-handlers/unknown/command", NULL);
	gconf_client_unset (client, "/desktop/gnome/url-handlers/ghelp/command", NULL);

	do_mail_action (&acme);
	do_www_action (&acme, NULL);
	do_help_action (&acme);

	res = substitute_url ("browser --open %s --tab", "https://example.org");
	g_assert_cmpstr (res, ==, "browser --open https://example.org --tab");
	g_free (res);

	res = substitute_url ("plain-browser", "https://example.org");
	g_assert_cmpstr (res, ==, "plain-browser");
	g_free (res);

	res = substitute_url ("open %s", NULL);
	g_assert_cmpstr (res, ==, "open ");
	g_free (res);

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
	g_assert_nonnull (folder);

	fake_bin = g_build_filename (folder, "bin", NULL);
	xset_log = g_build_filename (folder, "xset.out", NULL);
	write_fake_xset ();

	new_path = g_strconcat (fake_bin, ":", old_path ? old_path : "/usr/bin:/bin", NULL);
	g_setenv ("PATH", new_path, TRUE);
	g_setenv ("HOME", folder, TRUE);
	g_setenv ("DBUS_SYSTEM_BUS_ADDRESS", "unix:path=/nonexistent", TRUE);
	g_setenv ("PULSE_SERVER", "unix:/nonexistent", TRUE);

	gtk_init (&argc, &argv);

	g_test_add_func ("/multimedia-keys/sleep-logind", test_sleep_logind);
	g_test_add_func ("/multimedia-keys/sleep-fallback", test_sleep_fallback);
	g_test_add_func ("/multimedia-keys/url-handlers-and-substitute", test_url_handlers_and_substitute);
	status = g_test_run ();

	g_free (fake_bin);
	g_free (xset_log);
	return status;
}
