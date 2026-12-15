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

#ifndef __CPUFREQ_MONITOR_PROTECTED_H__
#define __CPUFREQ_MONITOR_PROTECTED_H__

#include "cpufreq-monitor.h"

typedef struct _CPUFreqMonitorProtected
{
	   guint  cpu;
	   gchar *freq;
	   gchar *perc;
	   gchar *unit;
	   gchar *governor;
	   GList *available_freqs;
	   guint  timeout_handler;
} CPUFreqMonitorProtected;

CPUFreqMonitorProtected *cpufreq_monitor_get_protected (CPUFreqMonitor *monitor);

/* Tells the applet what was read. Frequencies are in kHz, and 0 when unknown. */
void cpufreq_monitor_publish (CPUFreqMonitor *monitor, const gchar *governor, guint32 freq, guint32 max_freq);

#endif /* __CPUFREQ_MONITOR_PROTECTED_H__ */
