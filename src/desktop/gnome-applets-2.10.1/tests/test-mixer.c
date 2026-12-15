/* The volume applet's mixer, run against a private sound server with devices that make no sound */

#include <config.h>

#include <signal.h>

#include <gio/gio.h>
#include <glib/gstdio.h>

#include "mixer.h"
#include "wait.h"

static const char *program;
static GSubprocess *server;
static char *socket_path;

static gboolean
socket_exists (gpointer data)
{
	return g_file_test (socket_path, G_FILE_TEST_EXISTS);
}

static void
start_server (void)
{
	g_autofree char *config = g_test_build_filename (G_TEST_DIST, "data", "pipewire", "test.conf", NULL);
	g_autoptr (GError) error = NULL;

	g_remove (socket_path);
	server = g_subprocess_new (G_SUBPROCESS_FLAGS_STDOUT_SILENCE, &error, program, "-c", config, NULL);
	g_assert_no_error (error);
	test_wait (socket_exists, NULL);
}

static void
stop_server (void)
{
	g_subprocess_send_signal (server, SIGTERM);
	g_assert_true (g_subprocess_wait (server, NULL, NULL));
	g_clear_object (&server);
}

static gboolean
has_devices (gpointer data)
{
	return gva_mixer_get_devices (data, MIXER_PLAYBACK) && gva_mixer_get_devices (data, MIXER_RECORDING);
}

static gboolean
has_no_devices (gpointer data)
{
	return !gva_mixer_get_devices (data, MIXER_PLAYBACK) && !gva_mixer_get_devices (data, MIXER_RECORDING);
}

static GvaMixer *
connected_mixer (void)
{
	GvaMixer *mixer = gva_mixer_new ();

	test_wait (has_devices, mixer);
	return mixer;
}

static void
test_devices (void)
{
	g_autoptr (GvaMixer) mixer = connected_mixer ();
	const GList *speakers = gva_mixer_get_devices (mixer, MIXER_PLAYBACK);
	const GList *microphones = gva_mixer_get_devices (mixer, MIXER_RECORDING);
	const MixerDevice *speaker = speakers->data, *microphone = microphones->data;

	g_assert_null (speakers->next);
	g_assert_cmpstr (speaker->name, ==, "test-speakers");
	g_assert_cmpstr (speaker->label, ==, "Test Speakers");
	g_assert_cmpint (speaker->kind, ==, MIXER_PLAYBACK);

	/* The speakers' monitor records too, but isn't a device of its own. */
	g_assert_null (microphones->next);
	g_assert_cmpstr (microphone->name, ==, "test-microphone");
	g_assert_cmpint (microphone->kind, ==, MIXER_RECORDING);

	g_assert_true (gva_mixer_get_device (mixer, MIXER_PLAYBACK, "test-speakers") == speaker);
	g_assert_true (gva_mixer_get_device (mixer, MIXER_RECORDING, "missing") == microphone);
	g_assert_true (gva_mixer_get_device (mixer, MIXER_RECORDING, NULL) == microphone);
}

typedef struct {
	GvaMixer *mixer;
	guint32 volume;
	gboolean mute;
} Expected;

static gboolean
reads (gpointer data)
{
	const Expected *expected = data;
	const MixerDevice *speaker = gva_mixer_get_device (expected->mixer, MIXER_PLAYBACK, "test-speakers");
	const MixerDevice *microphone = gva_mixer_get_device (expected->mixer, MIXER_RECORDING, "test-microphone");

	return speaker && microphone && gva_mixer_get_volume (speaker) == expected->volume
	       && microphone->mute == expected->mute;
}

static void
test_changes (void)
{
	g_autoptr (GvaMixer) mixer = connected_mixer ();
	g_autoptr (GvaMixer) other = NULL;
	const MixerDevice *speaker = gva_mixer_get_device (mixer, MIXER_PLAYBACK, "test-speakers");

	gva_mixer_set_volume (mixer, speaker, 40);
	/* The mixer shows a change at once, before the server confirms it. */
	g_assert_cmpuint (gva_mixer_get_volume (gva_mixer_get_device (mixer, MIXER_PLAYBACK, "test-speakers")), ==, 40);
	gva_mixer_set_mute (mixer, gva_mixer_get_device (mixer, MIXER_RECORDING, "test-microphone"), TRUE);
	test_wait (reads, &(Expected) { mixer, 40, TRUE });

	/* A second program sees the changes on the server, and the first one sees the second's. */
	other = connected_mixer ();
	test_wait (reads, &(Expected) { other, 40, TRUE });
	gva_mixer_set_volume (other, gva_mixer_get_device (other, MIXER_PLAYBACK, "test-speakers"), 75);
	gva_mixer_set_mute (other, gva_mixer_get_device (other, MIXER_RECORDING, "test-microphone"), FALSE);
	test_wait (reads, &(Expected) { mixer, 75, FALSE });

	/* Volumes above full stay at full. */
	gva_mixer_set_volume (mixer, gva_mixer_get_device (mixer, MIXER_PLAYBACK, "test-speakers"), 250);
	test_wait (reads, &(Expected) { other, 100, FALSE });
}

static void
test_reconnect (void)
{
	g_autoptr (GvaMixer) mixer = connected_mixer ();

	stop_server ();
	test_wait (has_no_devices, mixer);
	start_server ();
	test_wait (has_devices, mixer);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	g_autofree char *run = g_build_filename (folder, "run", NULL);
	g_autofree char *address = NULL;
	gint32 status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 2);
	program = argv[1];

	/* The server and the mixer find each other here, away from the user's own sound server and settings. */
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
	g_test_add_func ("/mixer/devices", test_devices);
	g_test_add_func ("/mixer/changes", test_changes);
	g_test_add_func ("/mixer/reconnect", test_reconnect);
	status = g_test_run ();
	stop_server ();
	g_free (socket_path);
	return status;
}
