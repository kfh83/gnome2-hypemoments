/* Dial-up connections through NetworkManager, with a fake NetworkManager on a private bus */

#include <config.h>

#include "dial-up.h"
#include "fake-bus.h"
#include "wait.h"
#include "network-manager-skeletons.h"

#define PROFILE "/org/freedesktop/NetworkManager/Settings/1"
#define WIRELESS "/org/freedesktop/NetworkManager/Settings/2"
#define ACTIVE "/org/freedesktop/NetworkManager/ActiveConnection/1"

static GDBusConnection *connection;
static GDBusObjectManagerServer *manager;
static const char *profile_type = "gsm";
static gboolean refuse;
static char *failure;

static gboolean
get_settings (FakeNetworkManagerSettingsConnection *profile, GDBusMethodInvocation *invocation, gpointer data)
{
	const char *type = data ? data : profile_type;
	GVariantBuilder settings, common;

	g_variant_builder_init (&common, G_VARIANT_TYPE_VARDICT);
	g_variant_builder_add (&common, "{sv}", "type", g_variant_new_string (type));
	g_variant_builder_add (&common, "{sv}", "uuid", g_variant_new_string (data ? "u-2" : "u-1"));
	g_variant_builder_init (&settings, G_VARIANT_TYPE ("a{sa{sv}}"));
	g_variant_builder_add (&settings, "{sa{sv}}", "connection", &common);
	fake_network_manager_settings_connection_complete_get_settings (profile, invocation,
	                                                                g_variant_builder_end (&settings));
	return TRUE;
}

static FakeNetworkManagerConnectionActive *
active_connection (void)
{
	g_autoptr (GDBusObject) object = g_dbus_object_manager_get_object (G_DBUS_OBJECT_MANAGER (manager), ACTIVE);

	return object ? FAKE_NETWORK_MANAGER_CONNECTION_ACTIVE (
		g_dbus_object_get_interface (object, "org.freedesktop.NetworkManager.Connection.Active")) : NULL;
}

static gboolean
activate (FakeNetworkManager *service, GDBusMethodInvocation *invocation, const char *profile, const char *device,
          const char *specific, gpointer data)
{
	g_autoptr (GDBusObjectSkeleton) object = NULL;
	g_autoptr (FakeNetworkManagerConnectionActive) active = NULL;

	if (refuse) {
		g_dbus_method_invocation_return_dbus_error (invocation, "org.freedesktop.NetworkManager.PermissionDenied",
		                                            "Not allowed");
		return TRUE;
	}

	g_assert_cmpstr (profile, ==, PROFILE);
	object = g_dbus_object_skeleton_new (ACTIVE);
	active = fake_network_manager_connection_active_skeleton_new ();
	fake_network_manager_connection_active_set_connection (active, profile);
	fake_network_manager_connection_active_set_uuid (active, "u-1");
	fake_network_manager_connection_active_set_type_ (active, profile_type);
	fake_network_manager_connection_active_set_state (active, 1);
	g_dbus_object_skeleton_add_interface (object, G_DBUS_INTERFACE_SKELETON (active));
	g_dbus_object_manager_server_export (manager, object);
	fake_network_manager_complete_activate_connection (service, invocation, ACTIVE);
	return TRUE;
}

static gboolean
deactivate (FakeNetworkManager *service, GDBusMethodInvocation *invocation, const char *active, gpointer data)
{
	g_assert_cmpstr (active, ==, ACTIVE);
	g_assert_true (g_dbus_object_manager_server_unexport (manager, active));
	fake_network_manager_complete_deactivate_connection (service, invocation);
	return TRUE;
}

static void
add_profile (const char *path, const char *type)
{
	g_autoptr (GDBusObjectSkeleton) object = g_dbus_object_skeleton_new (path);
	g_autoptr (FakeNetworkManagerSettingsConnection) profile = fake_network_manager_settings_connection_skeleton_new ();

	g_signal_connect (profile, "handle-get-settings", G_CALLBACK (get_settings), (gpointer) type);
	g_dbus_object_skeleton_add_interface (object, G_DBUS_INTERFACE_SKELETON (profile));
	g_dbus_object_manager_server_export (manager, object);
}

static void
start_service (void)
{
	g_autoptr (GDBusObjectSkeleton) object = g_dbus_object_skeleton_new ("/org/freedesktop/NetworkManager");
	g_autoptr (FakeNetworkManager) service = fake_network_manager_skeleton_new ();

	manager = g_dbus_object_manager_server_new ("/org/freedesktop");
	g_signal_connect (service, "handle-activate-connection", G_CALLBACK (activate), NULL);
	g_signal_connect (service, "handle-deactivate-connection", G_CALLBACK (deactivate), NULL);
	g_dbus_object_skeleton_add_interface (object, G_DBUS_INTERFACE_SKELETON (service));
	g_dbus_object_manager_server_export (manager, object);
	add_profile (PROFILE, NULL);
	add_profile (WIRELESS, "802-11-wireless");
	g_dbus_object_manager_server_set_connection (manager, connection);
	fake_bus_own (connection, "org.freedesktop.NetworkManager");
}

typedef struct {
	DialUp *dial_up;
	DialUpState state;
} Wanted;

static gboolean
in_state (gpointer data)
{
	const Wanted *wanted = data;

	return dial_up_get_state (wanted->dial_up) == wanted->state;
}

static void
wait_for (DialUp *dial_up, DialUpState state)
{
	Wanted wanted = { dial_up, state };

	test_wait (in_state, &wanted);
}

static void
failed (DialUp *dial_up, const char *message, gpointer data)
{
	g_free (failure);
	failure = g_strdup (message);
}

static gboolean
has_failed (gpointer data)
{
	return failure != NULL;
}

static void
test_connect (void)
{
	g_autoptr (DialUp) dial_up = dial_up_new ();
	g_autofree char *uuid = NULL;
	FakeNetworkManagerConnectionActive *active;

	/* NetworkManager may start after the applet. */
	g_assert_cmpint (dial_up_get_state (dial_up), ==, DIAL_UP_MISSING);
	start_service ();
	wait_for (dial_up, DIAL_UP_DISCONNECTED);
	uuid = dial_up_get_uuid (dial_up);
	g_assert_cmpstr (uuid, ==, "u-1");
	g_assert_cmpint (dial_up_get_seconds (dial_up), ==, -1);

	dial_up_connect (dial_up);
	wait_for (dial_up, DIAL_UP_CONNECTING);
	active = active_connection ();
	fake_network_manager_connection_active_set_state (active, 2);
	wait_for (dial_up, DIAL_UP_CONNECTED);
	g_assert_cmpint (dial_up_get_seconds (dial_up), >=, 0);
	g_object_unref (active);

	dial_up_disconnect (dial_up);
	wait_for (dial_up, DIAL_UP_DISCONNECTED);
	g_assert_cmpint (dial_up_get_seconds (dial_up), ==, -1);

	/* A refusal is passed on with NetworkManager's message. */
	refuse = TRUE;
	g_signal_connect (dial_up, "failed", G_CALLBACK (failed), NULL);
	dial_up_connect (dial_up);
	test_wait (has_failed, NULL);
	g_assert_cmpstr (failure, ==, "Not allowed");
	refuse = FALSE;
}

static void
test_profile_changed (void)
{
	g_autoptr (DialUp) dial_up = dial_up_new ();
	g_autoptr (GDBusObject) object = NULL;
	g_autoptr (GDBusInterface) profile = NULL;

	wait_for (dial_up, DIAL_UP_DISCONNECTED);

	/* A profile that turns into another kind of connection is no longer the applet's. */
	profile_type = "802-3-ethernet";
	object = g_dbus_object_manager_get_object (G_DBUS_OBJECT_MANAGER (manager), PROFILE);
	profile = g_dbus_object_get_interface (object, "org.freedesktop.NetworkManager.Settings.Connection");
	fake_network_manager_settings_connection_emit_updated (FAKE_NETWORK_MANAGER_SETTINGS_CONNECTION (profile));
	wait_for (dial_up, DIAL_UP_MISSING);
	g_assert_null (dial_up_get_uuid (dial_up));
	profile_type = "gsm";
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	connection = fake_bus_start ();
	g_test_add_func ("/dial-up/connect", test_connect);
	g_test_add_func ("/dial-up/profile-changed", test_profile_changed);
	return g_test_run ();
}
