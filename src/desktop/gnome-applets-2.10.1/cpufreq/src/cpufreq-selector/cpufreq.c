#include "cpufreq.h"

#include <fcntl.h>
#include <unistd.h>

#include <gio/gunixoutputstream.h>

#ifndef CPU_DIR
#define CPU_DIR "/sys/devices/system/cpu"
#endif

static char *
setting_path (guint32 cpu, const char *setting)
{
	return g_strdup_printf ("%s/cpu%" G_GUINT32_FORMAT "/cpufreq/%s", CPU_DIR, cpu, setting);
}

static char *
read_setting (guint32 cpu, const char *setting, GError **error)
{
	g_autofree char *path = setting_path (cpu, setting);
	char *text = NULL;

	if (!g_file_get_contents (path, &text, NULL, error))
		return NULL;

	return g_strstrip (text);
}

static gboolean
read_frequency (guint32 cpu, const char *setting, guint32 *frequency, GError **error)
{
	g_autofree char *text = read_setting (cpu, setting, error);
	guint64 value;

	if (!text || !g_ascii_string_to_unsigned (text, 10, 0, G_MAXUINT32, &value, error))
		return FALSE;

	*frequency = (guint32) value;
	return TRUE;
}

static gboolean
write_setting (guint32 cpu, const char *setting, const char *value, GError **error)
{
	g_autofree char *path = setting_path (cpu, setting);
	g_autoptr (GOutputStream) stream = NULL;
	const gint32 file = open (path, O_WRONLY | O_TRUNC | O_CLOEXEC);

	if (file < 0) {
		const gint32 reason = errno;

		g_set_error (error, G_IO_ERROR, g_io_error_from_errno (reason),
		             "[!] Could not open %s: %s", path, g_strerror (reason));
		return FALSE;
	}

	stream = g_unix_output_stream_new (file, TRUE);
	if (g_output_stream_write (stream, value, strlen (value), NULL, error) >= 0)
		return TRUE;

	g_prefix_error (error, "[!] Could not write to %s: ", path);
	return FALSE;
}

static gboolean
write_frequency (guint32 cpu, const char *setting, guint32 frequency, GError **error)
{
	char value[16];

	g_snprintf (value, sizeof value, "%" G_GUINT32_FORMAT, frequency);
	return write_setting (cpu, setting, value, error);
}

gboolean
cpufreq_set_governor (guint32 cpu, const char *governor, GError **error)
{
	g_autofree char *text = read_setting (cpu, "scaling_available_governors", error);
	g_auto (GStrv) governors = NULL;

	if (!text)
		return FALSE;

	governors = g_strsplit (text, " ", -1);
	if (!g_strv_contains ((const char *const *) governors, governor)) {
		g_set_error (error, G_IO_ERROR, G_IO_ERROR_INVALID_ARGUMENT,
		             "[!] The processor has no governor named \"%s\". It offers: %s", governor, text);
		return FALSE;
	}

	return write_setting (cpu, "scaling_governor", governor, error);
}

/* The frequency nearest to the wanted one among those that the driver lists. Drivers without a list take any. */
static guint32
nearest_frequency (guint32 cpu, guint32 wanted)
{
	g_autofree char *text = read_setting (cpu, "scaling_available_frequencies", NULL);
	g_auto (GStrv) frequencies = NULL;
	guint32 nearest = wanted, distance = G_MAXUINT32;

	if (!text)
		return wanted;

	frequencies = g_strsplit (text, " ", -1);
	for (gsize i = 0; frequencies[i]; i++) {
		guint64 frequency;
		guint32 off;

		if (!g_ascii_string_to_unsigned (frequencies[i], 10, 1, G_MAXUINT32, &frequency, NULL))
			continue;

		off = frequency > wanted ? (guint32) frequency - wanted : wanted - (guint32) frequency;
		if (off < distance) {
			distance = off;
			nearest = (guint32) frequency;
		}
	}

	return nearest;
}

gboolean
cpufreq_set_frequency (guint32 cpu, guint32 frequency, GError **error)
{
	g_autofree char *governor = read_setting (cpu, "scaling_governor", error);
	guint32 slowest, fastest;

	if (!governor
	    || !read_frequency (cpu, "cpuinfo_min_freq", &slowest, error)
	    || !read_frequency (cpu, "cpuinfo_max_freq", &fastest, error))
		return FALSE;

	frequency = nearest_frequency (cpu, CLAMP (frequency, slowest, fastest));

	if (g_str_equal (governor, "userspace"))
		return write_frequency (cpu, "scaling_setspeed", frequency, error);

	/* The other governors move between two limits. The kernel refuses a lower limit above the upper one, so the
	 * limits are opened first.
	 */
	if (!write_frequency (cpu, "scaling_max_freq", fastest, error)
	    || !write_frequency (cpu, "scaling_min_freq", slowest, error))
		return FALSE;

	if (frequency - slowest < fastest - frequency)
		return write_frequency (cpu, "scaling_min_freq", frequency, error)
		       && cpufreq_set_governor (cpu, "powersave", error);

	return write_frequency (cpu, "scaling_max_freq", frequency, error)
	       && cpufreq_set_governor (cpu, "performance", error);
}
