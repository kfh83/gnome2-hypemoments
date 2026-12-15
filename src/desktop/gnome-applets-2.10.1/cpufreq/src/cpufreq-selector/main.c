#include <config.h>

#include <stdlib.h>

#include "cpufreq.h"

#define SERVICE_NAME "org.gnome.CPUFreqSelector"
#define SERVICE_PATH "/org/gnome/CPUFreqSelector"
#define SERVICE_ACTION "org.gnome.cpufreqselector.set"

#define IDLE_SECONDS 30

static const char introspection[] =
	"<node>"
	"  <interface name='" SERVICE_NAME "'>"
	"    <method name='SetFrequency'>"
	"      <arg name='cpu' type='u' direction='in'/>"
	"      <arg name='frequency' type='u' direction='in'/>"
	"    </method>"
	"    <method name='SetGovernor'>"
	"      <arg name='cpu' type='u' direction='in'/>"
	"      <arg name='governor' type='s' direction='in'/>"
	"    </method>"
	"  </interface>"
	"</node>";

static GMainLoop *loop;
static guint32 idle_id;
static guint32 pending_calls;
static gboolean failed;

static gboolean
quit_when_idle (gpointer data)
{
	g_main_loop_quit (loop);
	return G_SOURCE_REMOVE;
}

static void
begin_call (void)
{
	pending_calls++;
	if (idle_id)
		g_source_remove (idle_id);
	idle_id = 0;
}

static void
end_call (void)
{
	pending_calls--;
	if (!pending_calls)
		idle_id = g_timeout_add_seconds (IDLE_SECONDS, quit_when_idle, NULL);
}

static gboolean
carry_out (GDBusMethodInvocation *call, GError **error)
{
	GVariant *arguments = g_dbus_method_invocation_get_parameters (call);
	guint32 cpu;

	if (g_str_equal (g_dbus_method_invocation_get_method_name (call), "SetFrequency")) {
		guint32 frequency;

		g_variant_get (arguments, "(uu)", &cpu, &frequency);
		return cpufreq_set_frequency (cpu, frequency, error);
	} else {
		const char *governor;

		g_variant_get (arguments, "(u&s)", &cpu, &governor);
		return cpufreq_set_governor (cpu, governor, error);
	}
}

static void
authorization_checked (GObject *source, GAsyncResult *result, gpointer data)
{
	GDBusMethodInvocation *call = data;
	g_autoptr (GError) error = NULL;
	g_autoptr (GVariant) reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), result, &error);
	gboolean authorized = FALSE;

	if (reply)
		g_variant_get (reply, "((bb@a{ss}))", &authorized, NULL, NULL);

	if (reply && !authorized)
		g_dbus_method_invocation_return_error_literal (call, G_DBUS_ERROR, G_DBUS_ERROR_ACCESS_DENIED,
		                                               "[!] You aren't allowed to change the processor's speed.");
	else if (reply && carry_out (call, &error))
		g_dbus_method_invocation_return_value (call, NULL);
	else
		g_dbus_method_invocation_return_gerror (call, error);

	end_call ();
}

static void
method_called (GDBusConnection *connection, const char *sender, const char *path, const char *interface,
               const char *method, GVariant *arguments, GDBusMethodInvocation *call, gpointer data)
{
	const guint32 allow_user_interaction = 1;
	GVariantBuilder subject, details;

	begin_call ();

	g_variant_builder_init (&subject, G_VARIANT_TYPE_VARDICT);
	g_variant_builder_add (&subject, "{sv}", "name", g_variant_new_string (sender));
	g_variant_builder_init (&details, G_VARIANT_TYPE ("a{ss}"));

	/* There is no time limit, because the user may be typing a password. */
	g_dbus_connection_call (connection, "org.freedesktop.PolicyKit1", "/org/freedesktop/PolicyKit1/Authority",
	                        "org.freedesktop.PolicyKit1.Authority", "CheckAuthorization",
	                        g_variant_new ("((sa{sv})sa{ss}us)", "system-bus-name", &subject, SERVICE_ACTION,
	                                       &details, allow_user_interaction, ""),
	                        G_VARIANT_TYPE ("((bba{ss}))"), G_DBUS_CALL_FLAGS_NONE, G_MAXINT, NULL,
	                        authorization_checked, call);
}

static void
bus_acquired (GDBusConnection *connection, const char *name, gpointer data)
{
	static const GDBusInterfaceVTable methods = { .method_call = method_called };
	g_autoptr (GDBusNodeInfo) node = g_dbus_node_info_new_for_xml (introspection, NULL);

	g_dbus_connection_register_object (connection, SERVICE_PATH, node->interfaces[0], &methods,
	                                   NULL, NULL, NULL);
}

static void
name_lost (GDBusConnection *connection, const char *name, gpointer data)
{
	g_printerr ("[!] Could not own the name %s on the system bus.\n", name);
	failed = TRUE;
	g_main_loop_quit (loop);
}

int
main (void)
{
	guint32 owner;

	loop = g_main_loop_new (NULL, FALSE);
	idle_id = g_timeout_add_seconds (IDLE_SECONDS, quit_when_idle, NULL);
	owner = g_bus_own_name (G_BUS_TYPE_SYSTEM, SERVICE_NAME, G_BUS_NAME_OWNER_FLAGS_NONE,
	                        bus_acquired, NULL, name_lost, NULL, NULL);
	g_main_loop_run (loop);

	g_bus_unown_name (owner);
	g_main_loop_unref (loop);
	return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
