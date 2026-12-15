#include "fake-logind.h"

static const char interface_xml[] =
	"<node><interface name='org.freedesktop.login1.Manager'>"
	"<method name='CanSuspend'><arg type='s' direction='out'/></method>"
	"<method name='Suspend'><arg type='b' direction='in'/></method>"
	"</interface></node>";

static GTestDBus *bus;
static GDBusConnection *connection;
static GMainContext *context;
static GMainLoop *loop;
static GThread *thread;
static GMutex lock;
static GCond ready;
static gboolean running;

static void
handle_call (GDBusConnection *from, const char *sender, const char *path,
             const char *interface_name, const char *method,
             GVariant *arguments, GDBusMethodInvocation *invocation,
             gpointer data)
{
	FakeLogind *logind = data;

	if (g_str_equal (method, "CanSuspend")) {
		const char *ans = logind->can_suspend ? logind->can_suspend : "yes";
		g_dbus_method_invocation_return_value (invocation, g_variant_new ("(s)", ans));
		return;
	}

	if (g_str_equal (method, "Suspend")) {
		gboolean interactive = FALSE;
		g_variant_get (arguments, "(b)", &interactive);
		g_mutex_lock (&lock);
		logind->suspend_called = TRUE;
		logind->interactive = interactive;
		g_mutex_unlock (&lock);
		if (logind->fail_suspend) {
			g_dbus_method_invocation_return_dbus_error (
				invocation,
				"org.freedesktop.login1.OperationNotSupported",
				"Suspend disabled in test");
		} else {
			g_dbus_method_invocation_return_value (invocation, NULL);
		}
		return;
	}
	g_dbus_method_invocation_return_dbus_error (
		invocation, "org.freedesktop.DBus.Error.UnknownMethod", method);
}

static gpointer
run_logind (gpointer data)
{
	static const GDBusInterfaceVTable table = { .method_call = handle_call };
	g_autoptr (GDBusNodeInfo) info = g_dbus_node_info_new_for_xml (interface_xml, NULL);
	g_autoptr (GVariant) reply = NULL;

	g_main_context_push_thread_default (context);
	connection = g_dbus_connection_new_for_address_sync (
		g_test_dbus_get_bus_address (bus),
		G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
		G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
		NULL, NULL, NULL);
	g_assert_nonnull (connection);
	g_assert_cmpuint (g_dbus_connection_register_object (
		connection, "/org/freedesktop/login1", info->interfaces[0],
		&table, data, NULL, NULL), !=, 0);
	reply = g_dbus_connection_call_sync (
		connection, "org.freedesktop.DBus", "/", "org.freedesktop.DBus",
		"RequestName", g_variant_new ("(su)", "org.freedesktop.login1", 0),
		NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL);
	g_assert_nonnull (reply);

	g_mutex_lock (&lock);
	running = TRUE;
	g_cond_signal (&ready);
	g_mutex_unlock (&lock);
	g_main_loop_run (loop);

	g_dbus_connection_close_sync (connection, NULL, NULL);
	g_clear_object (&connection);
	g_main_context_pop_thread_default (context);
	return NULL;
}

void
fake_logind_start (FakeLogind *logind)
{
	g_autofree char *display = g_strdup (g_getenv ("DISPLAY"));

	bus = g_test_dbus_new (G_TEST_DBUS_NONE);
	g_test_dbus_up (bus);
	if (display != NULL)
		g_setenv ("DISPLAY", display, TRUE);
	g_setenv ("DBUS_SYSTEM_BUS_ADDRESS", g_test_dbus_get_bus_address (bus), TRUE);

	context = g_main_context_new ();
	loop = g_main_loop_new (context, FALSE);
	thread = g_thread_new ("fake-logind", run_logind, logind);
	g_mutex_lock (&lock);
	while (!running)
		g_cond_wait (&ready, &lock);
	g_mutex_unlock (&lock);
}

void
fake_logind_leave (void)
{
	g_main_loop_quit (loop);
	g_thread_join (thread);
	running = FALSE;
	g_main_loop_unref (loop);
	g_main_context_unref (context);
}

void
fake_logind_stop (void)
{
	g_test_dbus_down (bus);
	g_clear_object (&bus);
}
