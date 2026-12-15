#include "fake-bus.h"

static GTestDBus *bus;

GDBusConnection *
fake_bus_start (void)
{
	g_autofree char *display = g_strdup (g_getenv ("DISPLAY"));
	GDBusConnection *connection;

	bus = g_test_dbus_new (G_TEST_DBUS_NONE);
	/* This clears the display. */
	g_test_dbus_up (bus);
	if (display)
		g_setenv ("DISPLAY", display, TRUE);
	g_setenv ("DBUS_SYSTEM_BUS_ADDRESS", g_test_dbus_get_bus_address (bus), TRUE);

	connection = g_dbus_connection_new_for_address_sync (g_test_dbus_get_bus_address (bus),
		G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION, NULL, NULL, NULL);
	g_assert_nonnull (connection);
	return connection;
}

void
fake_bus_own (GDBusConnection *connection, const char *name)
{
	g_autoptr (GVariant) reply = g_dbus_connection_call_sync (connection, "org.freedesktop.DBus", "/",
		"org.freedesktop.DBus", "RequestName", g_variant_new ("(su)", name, 0), G_VARIANT_TYPE ("(u)"),
		G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL);

	g_assert_nonnull (reply);
}

void
fake_bus_stop (GDBusConnection *connection)
{
	g_dbus_connection_close_sync (connection, NULL, NULL);
	g_object_unref (connection);
	g_test_dbus_down (bus);
	g_clear_object (&bus);
}
