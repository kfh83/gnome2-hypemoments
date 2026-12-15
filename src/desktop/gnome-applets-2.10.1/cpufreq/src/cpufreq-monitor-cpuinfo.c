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

#include <config.h>

#include <glib/gi18n.h>

#include "cpufreq-monitor-cpuinfo.h"
#include "cpufreq-monitor-protected.h"

G_DEFINE_TYPE (CPUFreqMonitorCPUInfo, cpufreq_monitor_cpuinfo, TYPE_CPUFREQ_MONITOR)

/* The speed of a processor in kHz, or 0 when the kernel doesn't tell it. */
static guint32
read_speed (guint wanted_cpu)
{
	   g_autofree gchar *text = NULL;
	   g_auto (GStrv)    lines = NULL;
	   guint64           cpu = 0;
	   gsize             i;

	   if (!g_file_get_contents ("/proc/cpuinfo", &text, NULL, NULL))
			 return 0;

	   lines = g_strsplit (text, "\n", -1);
	   for (i = 0; lines[i]; i++) {
			 const gchar *value = strchr (lines[i], ':');

			 if (!value)
				    continue;

			 if (g_str_has_prefix (lines[i], "processor"))
				    cpu = g_ascii_strtoull (value + 1, NULL, 10);
			 else if (g_str_has_prefix (lines[i], "cpu MHz") && cpu == wanted_cpu)
				    return (guint32) (g_ascii_strtod (value + 1, NULL) * 1000);
	   }

	   return 0;
}

static void
cpufreq_monitor_cpuinfo_run (CPUFreqMonitor *monitor)
{
	   const guint32 speed = read_speed (cpufreq_monitor_get_cpu (monitor));

	   cpufreq_monitor_publish (monitor, _("Frequency Scaling Unsupported"), speed, speed);
}

static void
cpufreq_monitor_cpuinfo_init (CPUFreqMonitorCPUInfo *monitor)
{
}

static void
cpufreq_monitor_cpuinfo_class_init (CPUFreqMonitorCPUInfoClass *klass)
{
	   CPUFREQ_MONITOR_CLASS (klass)->run = cpufreq_monitor_cpuinfo_run;
}

CPUFreqMonitor *
cpufreq_monitor_cpuinfo_new (guint cpu)
{
	   return g_object_new (TYPE_CPUFREQ_MONITOR_CPUINFO, "cpu", cpu, NULL);
}
