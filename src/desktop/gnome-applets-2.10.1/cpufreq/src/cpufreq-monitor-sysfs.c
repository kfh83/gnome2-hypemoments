/*
 * GNOME CPUFreq Applet
 * Copyright (C) 2004 Carlos Garcia Campos <carlosgc@gnome.org>
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public
 *  License as published by the Free Software Foundation; either
 *  version 2 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public
 *  License along with this library; if not, write to the Free
 *  Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 * Authors : Carlos García Campos <carlosgc@gnome.org>
 */

#include <gio/gio.h>

#include "cpufreq-monitor-sysfs.h"
#include "cpufreq-monitor-protected.h"

G_DEFINE_TYPE (CPUFreqMonitorSysfs, cpufreq_monitor_sysfs, TYPE_CPUFREQ_MONITOR)

static gchar *
read_setting (CPUFreqMonitor *monitor, const gchar *setting)
{
	   g_autofree gchar *path = NULL;
	   gchar            *text = NULL;

	   path = g_strdup_printf (CPU_DIR "/cpu%u/cpufreq/%s", cpufreq_monitor_get_cpu (monitor), setting);
	   if (!g_file_get_contents (path, &text, NULL, NULL))
			 return NULL;

	   return g_strstrip (text);
}

static guint32
read_frequency (CPUFreqMonitor *monitor, const gchar *setting)
{
	   g_autofree gchar *text = read_setting (monitor, setting);
	   guint64           freq = 0;

	   if (text)
			 g_ascii_string_to_unsigned (text, 10, 0, G_MAXUINT32, &freq, NULL);

	   return (guint32) freq;
}

static gboolean
cpufreq_monitor_sysfs_get (gpointer gdata)
{
	   CPUFreqMonitor   *monitor = CPUFREQ_MONITOR (gdata);
	   g_autofree gchar *governor = read_setting (monitor, "scaling_governor");

	   cpufreq_monitor_publish (monitor, governor,
						   read_frequency (monitor, "scaling_cur_freq"),
						   read_frequency (monitor, "cpuinfo_max_freq"));
	   return TRUE;
}

static void
cpufreq_monitor_sysfs_run (CPUFreqMonitor *monitor)
{
	   CPUFreqMonitorProtected *private = cpufreq_monitor_get_protected (monitor);

	   cpufreq_monitor_sysfs_get (monitor);

	   if (private->timeout_handler == 0)
			 private->timeout_handler = g_timeout_add (1000, cpufreq_monitor_sysfs_get, monitor);
}

static gint
compare (gconstpointer a, gconstpointer b)
{
	   const guint64 aa = g_ascii_strtoull (a, NULL, 10);
	   const guint64 bb = g_ascii_strtoull (b, NULL, 10);

	   return (aa < bb) - (aa > bb);
}

static GList *
cpufreq_monitor_sysfs_get_available_frequencies (CPUFreqMonitor *monitor)
{
	   CPUFreqMonitorProtected *private = cpufreq_monitor_get_protected (monitor);
	   g_autofree gchar        *text = NULL;
	   g_auto (GStrv)           frequencies = NULL;
	   GList                   *list = NULL;
	   gsize                    i;

	   if (private->available_freqs)
			 return private->available_freqs;

	   text = read_setting (monitor, "scaling_available_frequencies");
	   if (!text) {
			 /* The driver picks the frequencies itself between these two. */
			 g_autofree gchar *fastest = read_setting (monitor, "cpuinfo_max_freq");
			 g_autofree gchar *slowest = read_setting (monitor, "cpuinfo_min_freq");

			 if (fastest && slowest)
				    text = g_strconcat (fastest, " ", slowest, NULL);
			 else
				    return NULL;
	   }

	   frequencies = g_strsplit (text, " ", 0);
	   for (i = 0; frequencies[i]; i++) {
			 if (g_ascii_strtoull (frequencies[i], NULL, 10) > 0
				&& !g_list_find_custom (list, frequencies[i], compare))
				    list = g_list_insert_sorted (list, g_strdup (frequencies[i]), compare);
	   }

	   private->available_freqs = list;
	   return list;
}

static void
cpufreq_monitor_sysfs_init (CPUFreqMonitorSysfs *monitor)
{
}

static void
cpufreq_monitor_sysfs_class_init (CPUFreqMonitorSysfsClass *klass)
{
	   CPUFreqMonitorClass *monitor_class = CPUFREQ_MONITOR_CLASS (klass);

	   monitor_class->run = cpufreq_monitor_sysfs_run;
	   monitor_class->get_available_frequencies = cpufreq_monitor_sysfs_get_available_frequencies;
}

CPUFreqMonitor *
cpufreq_monitor_sysfs_new (guint cpu)
{
	   return g_object_new (TYPE_CPUFREQ_MONITOR_SYSFS, "cpu", cpu, NULL);
}
