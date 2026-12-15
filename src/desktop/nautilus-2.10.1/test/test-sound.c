#include <config.h>
#include <libnautilus-private/nautilus-sound.h>
#include <glib/gstdio.h>
#include <math.h>
#include <string.h>

/* Previews go to OpenAL Soft's wave writer instead of a sound server. The meson test points the sound servers at
 * nothing, and main makes OpenAL the only audio sink GStreamer picks on its own. */
static char *output_path;

/* A 16-bit mono WAV file with a short 440 Hz tone. */
static char *
write_tone (const char *folder)
{
	enum { RATE = 8000, SAMPLES = RATE / 4 };
	static const char header[] =
		"RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x40\x1f\0\0\x80\x3e\0\0\x02\0\x10\0data\0\0\0\0";
	guint8 bytes[sizeof header - 1 + SAMPLES * 2];
	guint32 data_size = SAMPLES * 2;
	guint32 riff_size = sizeof bytes - 8;

	memcpy (bytes, header, sizeof header - 1);
	for (gsize i = 0; i < 4; i++) {
		bytes[4 + i] = (riff_size >> (8 * i)) & 0xff;
		bytes[40 + i] = (data_size >> (8 * i)) & 0xff;
	}
	for (gsize i = 0; i < SAMPLES; i++) {
		gint16 sample = (gint16) (16000.0 * sin (2.0 * G_PI * 440.0 * (double) i / RATE));
		bytes[44 + 2 * i] = (guint16) sample & 0xff;
		bytes[45 + 2 * i] = (guint16) sample >> 8;
	}

	char *path = g_build_filename (folder, "tone.wav", NULL);
	g_assert_true (g_file_set_contents (path, (const char *) bytes, sizeof bytes, NULL));
	return path;
}

/* Whether the wave writer's file has a sample that isn't silence after its 44-byte header. */
static gboolean
output_has_sound (void)
{
	char *contents;
	gsize length;
	gboolean found = FALSE;

	if (!g_file_get_contents (output_path, &contents, &length, NULL))
		return FALSE;
	for (gsize i = 44; i < length && !found; i++)
		found = contents[i] != 0;
	g_free (contents);
	return found;
}

static void
test_can_play (void)
{
	g_assert_true (nautilus_sound_can_play ("file:///tone.wav"));
	g_assert_false (nautilus_sound_can_play ("no-such-scheme:///tone.wav"));
	g_assert_false (nautilus_sound_can_play ("tone.wav"));
}

static void
test_play_reaches_output (void)
{
	char *tone = write_tone (g_getenv ("TEST_FOLDER"));
	char *uri = g_filename_to_uri (tone, NULL, NULL);
	gint64 deadline = g_get_monotonic_time () + 10 * G_USEC_PER_SEC;

	nautilus_sound_play (uri);
	while (!output_has_sound () && g_get_monotonic_time () < deadline) {
		if (!g_main_context_iteration (NULL, FALSE))
			g_usleep (10000);
	}
	nautilus_sound_stop ();

	g_assert_true (output_has_sound ());
	g_free (uri);
	g_free (tone);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	g_assert_nonnull (folder);

	output_path = g_build_filename (folder, "output.wav", NULL);
	char *config = g_build_filename (folder, "alsoft.conf", NULL);
	char *config_text = g_strdup_printf ("[general]\ndrivers = wave\n[wave]\nfile = %s\n", output_path);
	g_assert_true (g_file_set_contents (config, config_text, -1, NULL));
	g_setenv ("ALSOFT_CONF", config, TRUE);
	char *registry = g_build_filename (folder, "registry.bin", NULL);
	g_setenv ("GST_REGISTRY", registry, TRUE);
	g_setenv ("GST_PLUGIN_FEATURE_RANK",
		  "openalsink:PRIMARY,pulsesink:NONE,pipewiresink:NONE,alsasink:NONE,jackaudiosink:NONE,"
		  "oss4sink:NONE,osssink:NONE",
		  TRUE);

	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/sound/can-play", test_can_play);
	g_test_add_func ("/sound/play-reaches-output", test_play_reaches_output);
	gint32 result = g_test_run ();

	g_free (registry);
	g_free (config_text);
	g_free (config);
	g_free (output_path);
	return result;
}
