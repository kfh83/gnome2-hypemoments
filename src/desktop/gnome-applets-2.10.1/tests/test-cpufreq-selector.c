/* The processor speed service, run on a private bus with a fake polkit and fake processor files */

#include <config.h>

#include <string.h>

#include "fake-bus.h"
#include "wait.h"
#include "polkit-skeletons.h"

#define SERVICE "org.gnome.CPUFreqSelector"

static GDBusConnection *connection;
static GDBusConnection *client;
static gboolean authorized = TRUE;
static gint32 checks;

static gboolean
check_authorization (FakePolicyKit1Authority *authority, GDBusMethodInvocation *invocation, GVariant *subject,
                     const char *action, GVariant *details, guint32 flags, const char *cancellation, gpointer data)
{
	const char *kind;

	g_variant_get_child (subject, 0, "&s", &kind);
	g_assert_cmpstr (kind, ==, "system-bus-name");
	g_assert_cmpstr (action, ==, "org.gnome.cpufreqselector.set");
	/* The user may be asked for a password. */
	g_assert_cmpuint (flags, ==, 1);
	checks++;
	fake_policy_kit1_authority_complete_check_authorization (authority, invocation,
		g_variant_new ("(bb@a{ss})", authorized, FALSE, g_variant_new_array (G_VARIANT_TYPE ("{ss}"), NULL, 0)));
	return TRUE;
}

static char *
setting_path (const char *setting)
{
	return g_build_filename (g_getenv ("TEST_CPU_DIR"), "cpu0", "cpufreq", setting, NULL);
}

static void
write_setting (const char *setting, const char *value)
{
	g_autofree char *path = setting_path (setting);

	g_assert_true (g_file_set_contents (path, value, -1, NULL));
}

static char *
read_setting (const char *setting)
{
	g_autofree char *path = setting_path (setting);
	char *value = NULL;

	g_assert_true (g_file_get_contents (path, &value, NULL, NULL));
	return value;
}

/* Fake processor files with three frequencies, in kHz */
static void
make_processor (const char *governor)
{
	g_autofree char *folder = setting_path ("");

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	write_setting ("cpuinfo_min_freq", "800000\n");
	write_setting ("cpuinfo_max_freq", "2400000\n");
	write_setting ("scaling_available_frequencies", "800000 1600000 2400000 \n");
	write_setting ("scaling_available_governors", "performance powersave ondemand userspace\n");
	write_setting ("scaling_governor", governor);
	write_setting ("scaling_min_freq", "");
	write_setting ("scaling_max_freq", "");
	write_setting ("scaling_setspeed", "");
}

static GVariant *
call (const char *method, GVariant *arguments, GError **error)
{
	return g_dbus_connection_call_sync (client, SERVICE, "/org/gnome/CPUFreqSelector", SERVICE, method, arguments,
	                                    NULL, G_DBUS_CALL_FLAGS_NONE, 10000, NULL, error);
}

/* The service and the fake polkit share the main loop of the test, so the calls run in a thread. */
typedef struct {
	const char *method;
	GVariant *arguments;
	GVariant *reply;
	GError *error;
	gboolean done;
} Call;

static gpointer
run_call (gpointer data)
{
	Call *c = data;

	c->reply = call (c->method, c->arguments, &c->error);
	g_atomic_int_set (&c->done, TRUE);
	return NULL;
}

static gboolean
call_done (gpointer data)
{
	return g_atomic_int_get (&((Call *) data)->done);
}

/* Calls the service and returns its error message, or NULL when it succeeded. */
static char *
request (const char *method, GVariant *arguments)
{
	Call c = { .method = method, .arguments = g_variant_ref_sink (arguments) };
	GThread *thread = g_thread_new ("call", run_call, &c);

	test_wait (call_done, &c);
	g_thread_join (thread);
	g_variant_unref (c.arguments);
	if (c.reply) {
		g_variant_unref (c.reply);
		return NULL;
	}
	g_dbus_error_strip_remote_error (c.error);
	{
		char *message = g_strdup (c.error->message);

		g_error_free (c.error);
		return message;
	}
}

static void
test_frequency (void)
{
	g_autofree char *governor = NULL, *lower = NULL, *upper = NULL;

	/* A high speed raises the upper limit and lets the processor run at it. */
	make_processor ("ondemand");
	g_assert_null (request ("SetFrequency", g_variant_new ("(uu)", 0, 2100000)));
	governor = read_setting ("scaling_governor");
	lower = read_setting ("scaling_min_freq");
	upper = read_setting ("scaling_max_freq");
	g_assert_cmpstr (governor, ==, "performance");
	g_assert_cmpstr (lower, ==, "800000");
	g_assert_cmpstr (upper, ==, "2400000");
	g_free (governor);
	g_free (lower);
	g_free (upper);

	/* A low speed holds the lower limit at the nearest frequency and saves power. */
	make_processor ("ondemand");
	g_assert_null (request ("SetFrequency", g_variant_new ("(uu)", 0, 1000000)));
	governor = read_setting ("scaling_governor");
	lower = read_setting ("scaling_min_freq");
	upper = read_setting ("scaling_max_freq");
	g_assert_cmpstr (governor, ==, "powersave");
	g_assert_cmpstr (lower, ==, "800000");
	g_assert_cmpstr (upper, ==, "2400000");
}

static void
test_userspace (void)
{
	g_autofree char *speed = NULL, *lower = NULL;

	/* The userspace governor takes the speed itself, clamped to the processor's range. */
	make_processor ("userspace");
	g_assert_null (request ("SetFrequency", g_variant_new ("(uu)", 0, 9000000)));
	speed = read_setting ("scaling_setspeed");
	lower = read_setting ("scaling_min_freq");
	g_assert_cmpstr (speed, ==, "2400000");
	g_assert_cmpstr (lower, ==, "");
}

static void
test_governor (void)
{
	g_autofree char *governor = NULL, *message = NULL;

	make_processor ("ondemand");
	g_assert_null (request ("SetGovernor", g_variant_new ("(us)", 0, "powersave")));
	governor = read_setting ("scaling_governor");
	g_assert_cmpstr (governor, ==, "powersave");

	message = request ("SetGovernor", g_variant_new ("(us)", 0, "turbo"));
	g_assert_nonnull (strstr (message, "no governor named \"turbo\""));
}

static void
test_refused (void)
{
	g_autofree char *message = NULL, *governor = NULL, *missing = NULL;
	gint32 before = checks;

	make_processor ("ondemand");
	authorized = FALSE;
	message = request ("SetGovernor", g_variant_new ("(us)", 0, "powersave"));
	authorized = TRUE;
	g_assert_cmpint (checks, ==, before + 1);
	g_assert_nonnull (strstr (message, "allowed"));
	governor = read_setting ("scaling_governor");
	g_assert_cmpstr (governor, ==, "ondemand");

	/* A processor without files gives the file's error. */
	missing = request ("SetGovernor", g_variant_new ("(us)", 7, "powersave"));
	g_assert_nonnull (strstr (missing, "cpu7"));
}

static gboolean
service_owned (gpointer data)
{
	g_autoptr (GVariant) reply = g_dbus_connection_call_sync (client, "org.freedesktop.DBus", "/", "org.freedesktop.DBus",
		"NameHasOwner", g_variant_new ("(s)", SERVICE), G_VARIANT_TYPE ("(b)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL);
	gboolean owned = FALSE;

	if (reply)
		g_variant_get (reply, "(b)", &owned);
	return owned;
}

int
main (int argc, char **argv)
{
	g_autoptr (FakePolicyKit1Authority) authority = fake_policy_kit1_authority_skeleton_new ();
	g_autoptr (GSubprocess) service = NULL;
	g_autofree char *cpu_dir = g_build_filename (g_getenv ("TEST_FOLDER"), "cpu", NULL);
	g_autoptr (GError) error = NULL;
	gint32 status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 2);
	g_setenv ("TEST_CPU_DIR", cpu_dir, TRUE);

	connection = fake_bus_start ();
	g_signal_connect (authority, "handle-check-authorization", G_CALLBACK (check_authorization), NULL);
	g_assert_true (g_dbus_interface_skeleton_export (G_DBUS_INTERFACE_SKELETON (authority), connection,
	                                                 "/org/freedesktop/PolicyKit1/Authority", &error));
	fake_bus_own (connection, "org.freedesktop.PolicyKit1");
	client = g_dbus_connection_new_for_address_sync (g_getenv ("DBUS_SYSTEM_BUS_ADDRESS"),
		G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION, NULL, NULL, &error);
	g_assert_nonnull (client);

	service = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error, argv[1], NULL);
	g_assert_nonnull (service);
	test_wait (service_owned, NULL);

	g_test_add_func ("/cpufreq-selector/frequency", test_frequency);
	g_test_add_func ("/cpufreq-selector/userspace", test_userspace);
	g_test_add_func ("/cpufreq-selector/governor", test_governor);
	g_test_add_func ("/cpufreq-selector/refused", test_refused);
	status = g_test_run ();

	g_subprocess_force_exit (service);
	g_subprocess_wait (service, NULL, NULL);
	g_object_unref (client);
	fake_bus_stop (connection);
	return status;
}
