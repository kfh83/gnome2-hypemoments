/* Volume key backend (libpulse + dummy fallback) against a private PipeWire server */

#include <config.h>

#include <stdlib.h>
#include <signal.h>
#include <sys/prctl.h>
#include <gio/gio.h>
#include <glib/gstdio.h>

#include "acme-volume.h"
#include "acme-volume-pulse.h"
#include "acme-volume-dummy.h"
#include "wait.h"

static const char *pipewire_bin;
static GSubprocess *server;
static char *socket_path;

static gboolean
socket_exists (gpointer data)
{
	return g_file_test (socket_path, G_FILE_TEST_EXISTS);
}

static void
die_with_parent (gpointer data)
{
	prctl (PR_SET_PDEATHSIG, SIGTERM);
}

static void
start_server (void)
{
	g_autofree char *config = g_test_build_filename (G_TEST_DIST, "data", "pipewire", "test.conf", NULL);
	g_autoptr (GSubprocessLauncher) launcher = NULL;
	g_autoptr (GError) error = NULL;

	g_remove (socket_path);
	launcher = g_subprocess_launcher_new (G_SUBPROCESS_FLAGS_STDOUT_SILENCE |
	                                      G_SUBPROCESS_FLAGS_STDERR_SILENCE);
	g_subprocess_launcher_set_child_setup (launcher, die_with_parent, NULL, NULL);
	server = g_subprocess_launcher_spawn (launcher, &error, pipewire_bin, "-c", config, NULL);
	g_assert_no_error (error);
	test_wait (socket_exists, NULL);
}

static void
stop_server (void)
{
	if (server == NULL)
		return;
	g_subprocess_send_signal (server, SIGTERM);
	g_assert_true (g_subprocess_wait (server, NULL, NULL));
	g_clear_object (&server);
}

typedef struct {
	AcmeVolume *vol;
	int expected_vol;
	gboolean expected_mute;
} ExpectedState;

static gboolean
volume_matches (gpointer data)
{
	const ExpectedState *st = data;
	return acme_volume_get_volume (st->vol) == st->expected_vol &&
	       acme_volume_get_mute (st->vol) == st->expected_mute;
}

static gboolean
volume_ready (gpointer data)
{
	AcmeVolume *vol = data;
	/* Wait until the initial sink query has populated a non-zero volume or responded. */
	return acme_volume_get_volume (vol) > 0;
}

static void
test_pulse_volume (void)
{
	AcmeVolume *vol;
	AcmeVolume *other;

	vol = acme_volume_new ();
	g_assert_nonnull (vol);
	g_assert_true (ACME_IS_VOLUME_PULSE (vol));

	/* Wait for PipeWire null sink default volume to arrive. */
	test_wait (volume_ready, vol);

	/* Drop to 0, then raise from 0 (verifies pa_cvolume_set instead of pa_cvolume_scale on 0). */
	acme_volume_set_volume (vol, 0);
	test_wait (volume_matches, &(ExpectedState) { vol, 0, FALSE });

	acme_volume_set_volume (vol, 45);
	test_wait (volume_matches, &(ExpectedState) { vol, 45, FALSE });

	/* A second client sees the updated volume from the server. */
	other = acme_volume_new ();
	g_assert_true (ACME_IS_VOLUME_PULSE (other));
	test_wait (volume_matches, &(ExpectedState) { other, 45, FALSE });

	/* Mute toggle and explicit mute/unmute. */
	acme_volume_mute_toggle (vol);
	test_wait (volume_matches, &(ExpectedState) { other, 45, TRUE });
	acme_volume_set_mute (vol, FALSE);
	test_wait (volume_matches, &(ExpectedState) { other, 45, FALSE });

	/* Clamping above 100 and below 0, then leave at non-zero for reconnect test. */
	acme_volume_set_volume (vol, 250);
	test_wait (volume_matches, &(ExpectedState) { other, 100, FALSE });
	acme_volume_set_volume (vol, -10);
	test_wait (volume_matches, &(ExpectedState) { other, 0, FALSE });
	acme_volume_set_volume (vol, 50);
	test_wait (volume_matches, &(ExpectedState) { other, 50, FALSE });

	g_object_unref (other);
	g_object_unref (vol);
}

static void
test_reconnect_and_dummy (void)
{
	AcmeVolume *vol;
	AcmeVolume *dummy;

	vol = acme_volume_new ();
	g_assert_true (ACME_IS_VOLUME_PULSE (vol));
	test_wait (volume_ready, vol);

	/* Stop server: volume drops to 0, then reconnects after restart. */
	stop_server ();
	test_wait (volume_matches, &(ExpectedState) { vol, 0, FALSE });
	start_server ();
	test_wait (volume_ready, vol);
	acme_volume_set_volume (vol, 60);
	test_wait (volume_matches, &(ExpectedState) { vol, 60, FALSE });
	g_object_unref (vol);

	/* Dummy backend provides safe no-op defaults. */
	dummy = ACME_VOLUME (g_object_new (acme_volume_dummy_get_type (), NULL));
	g_assert_true (ACME_IS_VOLUME_DUMMY (dummy));
	g_assert_cmpint (acme_volume_get_volume (dummy), ==, 0);
	g_assert_false (acme_volume_get_mute (dummy));
	acme_volume_set_volume (dummy, 50);
	acme_volume_set_mute (dummy, TRUE);
	acme_volume_mute_toggle (dummy);
	g_object_unref (dummy);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	g_autofree char *run = g_build_filename (folder, "run", NULL);
	g_autofree char *address = NULL;
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 2);
	pipewire_bin = argv[1];
	atexit (stop_server);

	g_assert_cmpint (g_mkdir (run, 0700), ==, 0);
	socket_path = g_build_filename (run, "pulse", "native", NULL);
	g_setenv ("HOME", folder, TRUE);
	g_setenv ("XDG_CONFIG_HOME", folder, TRUE);
	g_setenv ("XDG_STATE_HOME", folder, TRUE);
	g_setenv ("XDG_RUNTIME_DIR", run, TRUE);
	address = g_strconcat ("unix:", socket_path, NULL);
	g_setenv ("PULSE_SERVER", address, TRUE);
	g_setenv ("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent", TRUE);
	g_setenv ("DBUS_SYSTEM_BUS_ADDRESS", "unix:path=/nonexistent", TRUE);
	g_unsetenv ("PIPEWIRE_REMOTE");
	g_unsetenv ("PIPEWIRE_RUNTIME_DIR");

	start_server ();
	g_test_add_func ("/volume/pulse", test_pulse_volume);
	g_test_add_func ("/volume/reconnect-and-dummy", test_reconnect_and_dummy);
	status = g_test_run ();
	stop_server ();
	g_free (socket_path);
	return status;
}
