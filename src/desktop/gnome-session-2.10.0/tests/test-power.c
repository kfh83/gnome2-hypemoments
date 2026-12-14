#include <config.h>
#include <stdio.h>
#include <string.h>
#include <gio/gunixsocketaddress.h>
#include <glib/gstdio.h>
#include <gio/gio.h>
#include <gtk/gtk.h>
#include <X11/Xauth.h>
#include "fake-logind.h"
#include "gsm-power.h"

static FakeLogind logind;
static char *requested;

static void
note_request (const char *method)
{
	requested = g_strdup (method);
}

static void
expect_request (const char *method)
{
	g_assert_cmpstr (requested, ==, method);
	g_clear_pointer (&requested, g_free);
}

static void
test_supports (void)
{
	logind.power_off = "yes";
	logind.reboot = "no";
	g_assert_true (gsm_power_supports (GSM_POWER_SHUT_DOWN));
	g_assert_false (gsm_power_supports (GSM_POWER_RESTART));

	logind.power_off = "challenge";
	logind.reboot = "yes";
	g_assert_false (gsm_power_supports (GSM_POWER_SHUT_DOWN));
	g_assert_true (gsm_power_supports (GSM_POWER_RESTART));
	expect_request (NULL);
}

static void
test_request (void)
{
	logind.power_off = logind.reboot = "yes";
	gsm_power_request (GSM_POWER_NONE);
	expect_request (NULL);
	gsm_power_request (GSM_POWER_SHUT_DOWN);
	expect_request ("PowerOff");
	gsm_power_request (GSM_POWER_RESTART);
	expect_request ("Reboot");
}

static void
test_refused (void)
{
	logind.power_off = "no";
	g_test_expect_message (G_LOG_DOMAIN, G_LOG_LEVEL_WARNING, "*No service*shut down*");
	gsm_power_request (GSM_POWER_SHUT_DOWN);
	g_test_assert_expected_messages ();
	expect_request (NULL);
}

/* GDM's part of the protocol. It accepts only the right cookie. */
static const char *greeting = "GDM 2.8.0.8";
static gboolean gdm_authenticated;
static char *gdm_action;

static void
serve (GSocketConnection *connection)
{
	g_autoptr (GDataInputStream) input = g_data_input_stream_new (g_io_stream_get_input_stream (G_IO_STREAM (connection)));
	GOutputStream *output = g_io_stream_get_output_stream (G_IO_STREAM (connection));
	char *line;

	while ((line = g_data_input_stream_read_line (input, NULL, NULL, NULL)) != NULL) {
		const char *answer = "ERROR 0 Not implemented";
		g_autofree char *reply = NULL;

		if (g_str_equal (line, "VERSION"))
			answer = greeting;
		else if (g_str_has_prefix (line, "AUTH_LOCAL ")) {
			gdm_authenticated = g_str_has_suffix (line, " 000102030405060708090a0b0c0d0eff");
			answer = gdm_authenticated ? "OK" : "ERROR 100 Not authenticated";
		} else if (gdm_authenticated && g_str_equal (line, "QUERY_LOGOUT_ACTION"))
			answer = "OK HALT;REBOOT;SUSPEND";
		else if (gdm_authenticated && g_str_has_prefix (line, "SET_LOGOUT_ACTION ")) {
			g_free (gdm_action);
			gdm_action = g_strdup (strchr (line, ' ') + 1);
			answer = "OK";
		}
		reply = g_strconcat (answer, "\n", NULL);
		g_output_stream_write_all (output, reply, strlen (reply), NULL, NULL, NULL);
		g_free (line);
	}
}

static GSocketListener *gdm;
static GCancellable *gdm_stop;
static GThread *gdm_thread;

static gpointer
run_gdm (gpointer data)
{
	for (;;) {
		g_autoptr (GSocketConnection) connection = g_socket_listener_accept (gdm, NULL, gdm_stop, NULL);

		if (connection == NULL)
			return NULL;
		serve (connection);
	}
}

static void
start_gdm (void)
{
	g_autoptr (GSocketAddress) address = g_unix_socket_address_new (g_getenv ("TEST_GDM_SOCKET"));

	gdm = g_socket_listener_new ();
	gdm_stop = g_cancellable_new ();
	g_assert_true (g_socket_listener_add_address (gdm, address, G_SOCKET_TYPE_STREAM, G_SOCKET_PROTOCOL_DEFAULT, NULL, NULL, NULL));
	gdm_thread = g_thread_new ("gdm", run_gdm, NULL);
}

static void
stop_gdm (void)
{
	g_cancellable_cancel (gdm_stop);
	g_thread_join (gdm_thread);
	g_socket_listener_close (gdm);
	g_object_unref (gdm);
	g_object_unref (gdm_stop);
	g_unlink (g_getenv ("TEST_GDM_SOCKET"));
	gdm_authenticated = FALSE;
}

static void
write_cookie (void)
{
	const char *display = strchr (gdk_display_get_name (gdk_display_get_default ()), ':') + 1;
	g_auto (GStrv) number = g_strsplit (display, ".", 2);
	char cookie[16];
	Xauth entry = { FamilyLocal, 4, (char *) "host", strlen (number[0]), number[0], 18, (char *) "MIT-MAGIC-COOKIE-1", 16, cookie };
	FILE *file = fopen (g_getenv ("XAUTHORITY"), "w");
	int i;

	for (i = 0; i < 16; i++)
		cookie[i] = i;
	cookie[15] = (char) 0xff;
	g_assert_nonnull (file);
	g_assert_true (XauWriteAuth (file, &entry));
	fclose (file);
}

/* GDM's answers are kept for a second. */
static void
forget_answers (void)
{
	g_usleep (2100000);
}

/* Another server in GDM's place doesn't get the cookie. */
static void
test_not_gdm (void)
{
	start_gdm ();
	forget_answers ();
	greeting = "GNU";
	g_test_expect_message (G_LOG_DOMAIN, G_LOG_LEVEL_WARNING, "*protocol version*");
	g_assert_false (gsm_power_gdm.supports (GSM_POWER_SHUT_DOWN));
	g_test_assert_expected_messages ();
	g_assert_false (gdm_authenticated);
	greeting = "GDM 2.8.0.8";
	stop_gdm ();
}

static void
test_gdm (void)
{
	start_gdm ();
	forget_answers ();
	logind.power_off = "no";
	g_assert_true (gsm_power_supports (GSM_POWER_SHUT_DOWN));
	gsm_power_request (GSM_POWER_SHUT_DOWN);
	g_assert_cmpstr (gdm_action, ==, "HALT");
	gsm_power_gdm.request (GSM_POWER_RESTART);
	g_assert_cmpstr (gdm_action, ==, "REBOOT");
	expect_request (NULL);
	stop_gdm ();
}

static void
test_no_service (void)
{
	g_assert_false (gsm_power_logind.supports (GSM_POWER_SHUT_DOWN));
	g_assert_false (gsm_power_logind.request (GSM_POWER_SHUT_DOWN));
}

int
main (int argc, char **argv)
{
	int result;

	g_setenv ("TEST_GDM_SOCKET", g_build_filename (g_getenv ("TEST_FOLDER"), "gdm", NULL), TRUE);
	g_setenv ("XAUTHORITY", g_build_filename (g_getenv ("TEST_FOLDER"), "cookies", NULL), TRUE);
	g_test_init (&argc, &argv, NULL);
	logind.requested = note_request;
	fake_logind_start (&logind);
	gtk_init (&argc, &argv);
	write_cookie ();

	g_test_add_func ("/power/supports", test_supports);
	g_test_add_func ("/power/request", test_request);
	g_test_add_func ("/power/refused", test_refused);
	g_test_add_func ("/power/not-gdm", test_not_gdm);
	g_test_add_func ("/power/gdm", test_gdm);
	result = g_test_run ();

	fake_logind_leave ();
	if (result == 0)
		test_no_service ();
	fake_logind_stop ();
	return result;
}
