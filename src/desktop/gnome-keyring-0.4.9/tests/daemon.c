#include <gio/gio.h>

#include "daemon.h"

#define SERVICE_NAME "org.freedesktop.secrets"
#define LOGIN_PASSWORD "login password"

static GTestDBus *bus;
static GSubprocess *daemon_process;

void
test_bus_start (void)
{
	bus = g_test_dbus_new (G_TEST_DBUS_NONE);
	g_test_dbus_up (bus);
}

void
test_bus_stop (void)
{
	g_test_dbus_down (bus);
	g_clear_object (&bus);
}

static gboolean
service_running (void)
{
	GDBusConnection *connection = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
	GVariant *reply;
	gboolean running;

	reply = g_dbus_connection_call_sync (connection, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
					     "NameHasOwner", g_variant_new ("(s)", SERVICE_NAME), G_VARIANT_TYPE ("(b)"),
					     G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL);
	g_assert_nonnull (reply);
	g_variant_get (reply, "(b)", &running);
	g_variant_unref (reply);
	g_object_unref (connection);
	return running;
}

static void
wait_for_service (gboolean running)
{
	guint i;

	/* The tests may not run the main loop here, because some check what happens without one. */
	for (i = 0; i < 1000 && service_running () != running; i++)
		g_usleep (10 * 1000);
	g_assert_cmpint (service_running (), ==, running);
}

void
test_daemon_start (void)
{
	GError *error = NULL;
	GOutputStream *input;

	daemon_process = g_subprocess_new (G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_SILENCE | G_SUBPROCESS_FLAGS_STDERR_SILENCE,
					   &error, g_getenv ("GNOME_KEYRING_DAEMON"), "--foreground", "--unlock", "--components=secrets", NULL);
	g_assert_no_error (error);
	input = g_subprocess_get_stdin_pipe (daemon_process);
	g_output_stream_write_all (input, LOGIN_PASSWORD, sizeof (LOGIN_PASSWORD) - 1, NULL, NULL, &error);
	g_assert_no_error (error);
	g_output_stream_close (input, NULL, &error);
	g_assert_no_error (error);
	wait_for_service (TRUE);
}

void
test_daemon_stop (void)
{
	g_subprocess_force_exit (daemon_process);
	g_subprocess_wait (daemon_process, NULL, NULL);
	g_clear_object (&daemon_process);
	wait_for_service (FALSE);
}

void
test_wait (const gboolean *done)
{
	while (!*done)
		g_main_context_iteration (NULL, TRUE);
}
