/* Make sound files and find out which one was played. The programs run with alsa.conf from this folder. */
#ifndef PLAYED_SOUND_H
#define PLAYED_SOUND_H

#include <glib/gstdio.h>
#include <libgnome/gnome-sound.h>

#define SAMPLES 4410

static char *
in_home (const char *name)
{
	return g_build_filename (g_getenv ("HOME"), name, NULL);
}

static void
write_file (const char *name, const void *data, gssize length)
{
	g_autofree char *path = in_home (name);
	g_autofree char *folder = g_path_get_dirname (path);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_true (g_file_set_contents (path, data, length, NULL));
}

/* A mono WAV file in which every sample has the same value, so the output tells which file played. */
static void
write_wav (const char *name, gint16 value)
{
	struct {
		char riff[4]; guint32 riff_size; char wave[4];
		char fmt[4]; guint32 fmt_size; guint16 format, channels; guint32 rate, bytes; guint16 align, bits;
		char data[4]; guint32 data_size; gint16 samples[SAMPLES];
	} wav = {
		{ 'R', 'I', 'F', 'F' }, GUINT32_TO_LE (sizeof wav - 8), { 'W', 'A', 'V', 'E' },
		{ 'f', 'm', 't', ' ' }, GUINT32_TO_LE (16), GUINT16_TO_LE (1), GUINT16_TO_LE (1),
		GUINT32_TO_LE (44100), GUINT32_TO_LE (88200), GUINT16_TO_LE (2), GUINT16_TO_LE (16),
		{ 'd', 'a', 't', 'a' }, GUINT32_TO_LE (sizeof wav.samples), { 0 },
	};
	int i;

	for (i = 0; i < SAMPLES; i++)
		wav.samples[i] = GINT16_TO_LE (value);
	write_file (name, &wav, sizeof wav);
}

/* The value of the samples that were played, or 0 when nothing plays within the time. */
static int
wait_for_sound (int milliseconds)
{
	g_autofree char *path = in_home ("played");
	int value = 0;

	for (; value == 0 && milliseconds > 0; milliseconds -= 10) {
		g_autofree char *data = NULL;
		gsize length, i;

		g_usleep (10000);
		if (!g_file_get_contents (path, &data, &length, NULL))
			continue;
		for (i = 0; value == 0 && i < length / 2; i++)
			value = GINT16_FROM_LE (((gint16 *) data)[i]);
	}

	/* Stopping and starting leaves no sound behind for the next check. */
	gnome_sound_shutdown ();
	gnome_sound_init (NULL);
	g_unlink (path);
	return value;
}

#endif
