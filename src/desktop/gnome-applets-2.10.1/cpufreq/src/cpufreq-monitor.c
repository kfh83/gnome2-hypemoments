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


#include <gnome.h>

#include "cpufreq-monitor.h"
#include "cpufreq-monitor-protected.h"

#define CPUFREQ_MONITOR_GET_PROTECTED(obj) cpufreq_monitor_get_protected (obj)

enum {
	   PROP_0,
	   PROP_CPU
};

static void   cpufreq_monitor_finalize                (GObject *object);

static void   cpufreq_monitor_set_property            (GObject  *object, guint prop_id,
											const GValue *value, GParamSpec *spec);
static void   cpufreq_monitor_get_property            (GObject  *object, guint prop_id,
											GValue *value, GParamSpec *spec);

/* The subclasses reach the private data as the protected part. */
typedef CPUFreqMonitorProtected CPUFreqMonitorPrivate;

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (CPUFreqMonitor, cpufreq_monitor, G_TYPE_OBJECT)

CPUFreqMonitorProtected *
cpufreq_monitor_get_protected (CPUFreqMonitor *monitor)
{
	   return cpufreq_monitor_get_instance_private (monitor);
}

static void
cpufreq_monitor_init (CPUFreqMonitor *monitor)
{
}

static void
cpufreq_monitor_class_init (CPUFreqMonitorClass *klass)
{
	   GObjectClass        *object_class = G_OBJECT_CLASS (klass);
	   object_class->set_property = cpufreq_monitor_set_property;
	   object_class->get_property = cpufreq_monitor_get_property;

	   /* Porperties */
	   g_object_class_install_property (object_class, PROP_CPU,
								 g_param_spec_uint ("cpu", NULL, NULL,
												0, /* MIN_UINT */
												G_MAXUINT,
												0, /* Default */
												G_PARAM_CONSTRUCT | G_PARAM_WRITABLE ));

	   /* Signals */
	   klass->signals[CHANGED] =
			 g_signal_new ("changed",
						G_TYPE_FROM_CLASS (klass),
						G_SIGNAL_RUN_LAST,
						G_STRUCT_OFFSET (CPUFreqMonitorClass, changed),
						NULL, NULL,
						g_cclosure_marshal_VOID__VOID,
						G_TYPE_NONE, 0);
	   
	   object_class->finalize = cpufreq_monitor_finalize;
}

static void
cpufreq_monitor_finalize (GObject *object)
{
	   CPUFreqMonitorProtected *private;

	   g_return_if_fail (IS_CPUFREQ_MONITOR (object));

	   private = CPUFREQ_MONITOR_GET_PROTECTED (CPUFREQ_MONITOR (object));

	   if (private->timeout_handler > 0)
			 g_source_remove (private->timeout_handler);

	   g_free (private->freq);
	   g_free (private->perc);
	   g_free (private->unit);
	   g_free (private->governor);
	   g_list_free_full (private->available_freqs, g_free);

	   G_OBJECT_CLASS (cpufreq_monitor_parent_class)->finalize (object);
}

gchar *
cpufreq_human_readable_freq (guint32 freq)
{
	   const guint32 divisor = freq > 999999 ? 1000000 : 1000;

	   if (divisor == 1000 || freq % divisor == 0)
			 return g_strdup_printf ("%" G_GUINT32_FORMAT, freq / divisor);
	   else
			 return g_strdup_printf ("%3.2f", (gdouble) freq / divisor);
}

const gchar *
cpufreq_human_readable_unit (guint32 freq)
{
	   return freq > 999999 ? "GHz" : "MHz";
}

static gboolean
replace_text (gchar **place, gchar *text)
{
	   const gboolean changed = g_strcmp0 (*place, text) != 0;

	   g_free (*place);
	   *place = text;
	   return changed;
}

void
cpufreq_monitor_publish (CPUFreqMonitor *monitor, const gchar *governor, guint32 freq, guint32 max_freq)
{
	   CPUFreqMonitorProtected *private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);
	   gboolean                 changed;

	   changed = replace_text (&private->governor, g_strdup (governor));
	   changed |= replace_text (&private->freq, freq ? cpufreq_human_readable_freq (freq) : NULL);
	   changed |= replace_text (&private->unit, freq ? g_strdup (cpufreq_human_readable_unit (freq)) : NULL);
	   changed |= replace_text (&private->perc, freq && max_freq
					 ? g_strdup_printf ("%" G_GUINT64_FORMAT "%%", (guint64) freq * 100 / max_freq) : NULL);

	   if (changed)
			 g_signal_emit (monitor, CPUFREQ_MONITOR_GET_CLASS (monitor)->signals[CHANGED], 0);
}

static void
cpufreq_monitor_set_property (GObject  *object, guint prop_id, const GValue *value,
						GParamSpec *spec)
{
	   CPUFreqMonitor          *monitor;
	   CPUFreqMonitorProtected *private;

	   g_return_if_fail (IS_CPUFREQ_MONITOR (object));

	   monitor = CPUFREQ_MONITOR (object);
	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   switch (prop_id) {
	   case PROP_CPU:
			 private->cpu = g_value_get_uint (value);
			 break;
	   default:
			 break;
	   }
}

/* Is it neccesary?? */
static void
cpufreq_monitor_get_property (GObject  *object, guint prop_id, GValue *value,
						GParamSpec *spec)
{
	   CPUFreqMonitor          *monitor;
	   CPUFreqMonitorProtected *private;

	   g_return_if_fail (IS_CPUFREQ_MONITOR (object));

	   monitor = CPUFREQ_MONITOR (object);
	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   switch (prop_id) {
	   case PROP_CPU:
			 g_value_set_uint (value, private->cpu);
			 break;
	   default:
			 G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, spec);
	   }
}

void
cpufreq_monitor_run (CPUFreqMonitor *monitor)
{
	   g_return_if_fail (IS_CPUFREQ_MONITOR (monitor));

	   if (CPUFREQ_MONITOR_GET_CLASS (monitor)->run) {
			 return CPUFREQ_MONITOR_GET_CLASS (monitor)->run (monitor);
	   } else {
			 return;
	   }
}

GList *
cpufreq_monitor_get_available_frequencies (CPUFreqMonitor *monitor)
{
	   g_return_val_if_fail (IS_CPUFREQ_MONITOR (monitor), NULL);

	   if (CPUFREQ_MONITOR_GET_CLASS (monitor)->get_available_frequencies) {
			 return CPUFREQ_MONITOR_GET_CLASS (monitor)->get_available_frequencies (monitor);
	   } else {
			 return NULL;
	   }
}

guint
cpufreq_monitor_get_cpu (CPUFreqMonitor *monitor)
{
	   CPUFreqMonitorProtected *private;
	   
	   g_return_val_if_fail (IS_CPUFREQ_MONITOR (monitor), 0);

	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   return private->cpu;
}

gchar *
cpufreq_monitor_get_governor (CPUFreqMonitor *monitor)
{
	   CPUFreqMonitorProtected *private;
	   
	   g_return_val_if_fail (IS_CPUFREQ_MONITOR (monitor), NULL);

	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   return g_strdup (private->governor);
}

gchar *
cpufreq_monitor_get_frequency (CPUFreqMonitor *monitor)
{
	   CPUFreqMonitorProtected *private;
	   
	   g_return_val_if_fail (IS_CPUFREQ_MONITOR (monitor), NULL);

	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   return g_strdup (private->freq);
}

gchar *
cpufreq_monitor_get_percentage (CPUFreqMonitor *monitor)
{
	   CPUFreqMonitorProtected *private;
	   
	   g_return_val_if_fail (IS_CPUFREQ_MONITOR (monitor), NULL);

	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   return g_strdup (private->perc);
}

gchar *
cpufreq_monitor_get_unit (CPUFreqMonitor *monitor)
{
	   CPUFreqMonitorProtected *private;
	   
	   g_return_val_if_fail (IS_CPUFREQ_MONITOR (monitor), NULL);

	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   return g_strdup (private->unit);
}

void
cpufreq_monitor_set_cpu (CPUFreqMonitor *monitor, guint cpu)
{
	   CPUFreqMonitorProtected *private;
	   
	   g_return_if_fail (IS_CPUFREQ_MONITOR (monitor));

	   private = CPUFREQ_MONITOR_GET_PROTECTED (monitor);

	   if (private->cpu != cpu) {
			 private->cpu = cpu;
			 g_list_free_full (private->available_freqs, g_free);
			 private->available_freqs = NULL;
			 cpufreq_monitor_run (monitor);
	   }
}

	   
