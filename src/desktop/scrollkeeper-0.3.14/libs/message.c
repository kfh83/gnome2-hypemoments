/* copyright (C) 2001 Sun Microsystems, Inc. and Dan Mueth */

/*
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include <config.h>

#include <config.h>
#include <errno.h>
#include <stdio.h>
#include <glib/gstdio.h>
#include <scrollkeeper.h>

#define MAX_LOG_SIZE (1 << 24)

static FILE *
open_log (void)
{
	static gboolean failed = FALSE;
	GStatBuf buf;
	FILE *log;

	if (failed)
		return NULL;

	if (g_stat (sk_log_file, &buf) == 0 && buf.st_size >= MAX_LOG_SIZE) {
		char *rotated = g_strconcat (sk_log_file, ".1", NULL);
		g_rename (sk_log_file, rotated);
		g_free (rotated);
	}

	log = g_fopen (sk_log_file, "a");
	if (log == NULL) {
		failed = TRUE;
		g_printerr ("[!] Cannot write to log file: %s : %s\n", sk_log_file, g_strerror (errno));
	}

	return log;
}

void
sk_message (SkOutput output, SkOutput level, const char *origin, const char *format, ...)
{
	va_list args;
	char *message;
	FILE *log;

	va_start (args, format);
	message = g_strdup_vprintf (format, args);
	va_end (args);

	if (output >= level)
		g_printerr ("%s", message);

	log = open_log ();
	if (log != NULL) {
		GDateTime *now = g_date_time_new_now_local ();
		char *date = g_date_time_format (now, "%b %d %X");

		fprintf (log, "%s %s: %s", date, origin, message);
		fclose (log);
		g_free (date);
		g_date_time_unref (now);
	}

	g_free (message);
}
