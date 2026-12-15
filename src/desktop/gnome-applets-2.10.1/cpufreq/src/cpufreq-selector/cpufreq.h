#ifndef CPUFREQ_H
#define CPUFREQ_H

#include <gio/gio.h>

/* Both functions write to the kernel's files and need its permission to do so. Frequencies are in kHz. */

gboolean cpufreq_set_governor (guint32 cpu, const char *governor, GError **error);

/* Holds the processor at the frequency, or at the nearest one that it offers. */
gboolean cpufreq_set_frequency (guint32 cpu, guint32 frequency, GError **error);

#endif
