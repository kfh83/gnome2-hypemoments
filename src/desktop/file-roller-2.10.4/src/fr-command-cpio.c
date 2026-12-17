/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

/*
 *  File-Roller
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Street #330, Boston, MA 02111-1307, USA.
 */

#include <config.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <glib.h>
#include <gnome.h>
#include <libgnomevfs/gnome-vfs-types.h>
#include <libgnomevfs/gnome-vfs-mime.h>

#include "file-data.h"
#include "file-utils.h"
#include "fr-command.h"
#include "fr-command-cpio.h"

static void fr_command_cpio_class_init (gpointer       class,
					gpointer       class_data);
static void fr_command_cpio_init       (GTypeInstance *instance,
					gpointer       g_class);
static void fr_command_cpio_finalize   (GObject       *object);

static FRCommandClass *parent_class = NULL;


static time_t
mktime_from_string (const char *month,
		    const char *mday,
		    const char *year_or_time)
{
	static const char *months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
					"Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
	struct tm tm = {0, };
	time_t now;
	struct tm *now_tm;

	now = time (NULL);
	now_tm = localtime (&now);
	if (now_tm != NULL)
		tm.tm_year = now_tm->tm_year;
	tm.tm_isdst = -1;

	if (month != NULL) {
		int i;
		for (i = 0; i < 12; i++)
			if (strcmp (months[i], month) == 0) {
				tm.tm_mon = i;
				break;
			}
	}
	if (mday != NULL)
		tm.tm_mday = atoi (mday);

	if (year_or_time != NULL) {
		if (strchr (year_or_time, ':') != NULL) {
			char **parts = g_strsplit (year_or_time, ":", 2);
			if (parts[0] != NULL) {
				tm.tm_hour = atoi (parts[0]);
				if (parts[1] != NULL)
					tm.tm_min = atoi (parts[1]);
			}
			g_strfreev (parts);
		} else {
			tm.tm_year = atoi (year_or_time) - 1900;
		}
	}

	return mktime (&tm);
}


static void
list__process_line (char     *line,
		    gpointer  data)
{
	FileData   *fdata;
	FRCommand  *comm = FR_COMMAND (data);
	char      **fields;
	const char *name_field;

	g_return_if_fail (line != NULL);

	if (line[0] == 'd' || line[0] == '\0')
		return;

	fields = split_line (line, 8);
	if (fields == NULL || fields[4] == NULL || fields[5] == NULL ||
	    fields[6] == NULL || fields[7] == NULL) {
		g_strfreev (fields);
		return;
	}

	fdata = file_data_new ();
	fdata->size = atol (fields[4]);
	fdata->modified = mktime_from_string (fields[5], fields[6], fields[7]);
	g_strfreev (fields);

	name_field = get_last_field (line, 9);
	if (name_field == NULL || *name_field == '\0') {
		file_data_free (fdata);
		return;
	}

	fields = g_strsplit (name_field, " -> ", 2);
	if (fields[1] == NULL) {
		g_strfreev (fields);
		fields = g_strsplit (name_field, " link to ", 2);
	}

	if (*(fields[0]) == '/') {
		fdata->full_path = g_strdup (fields[0]);
		fdata->original_path = fdata->full_path;
	} else {
		fdata->full_path = g_strconcat ("/", fields[0], NULL);
		fdata->original_path = fdata->full_path + 1;
	}

	if (fields[1] != NULL)
		fdata->link = g_strdup (fields[1]);
	g_strfreev (fields);

	fdata->name = g_strdup (file_name_from_path (fdata->full_path));
	fdata->path = remove_level_from_path (fdata->full_path);
	fdata->type = gnome_vfs_mime_type_from_name_or_default (fdata->name, GNOME_VFS_MIME_TYPE_UNKNOWN);

	if (*fdata->name == 0)
		file_data_free (fdata);
	else
		comm->file_list = g_list_prepend (comm->file_list, fdata);
}


static void
fr_command_cpio_list (FRCommand *comm)
{
	fr_process_set_out_line_func (FR_COMMAND (comm)->process,
				      list__process_line,
				      comm);

	fr_process_begin_command (comm->process, "cpio");
	fr_process_add_arg (comm->process, "--list");
	fr_process_add_arg (comm->process, "--force-local");
	fr_process_add_arg (comm->process, "--verbose");
	fr_process_add_arg (comm->process, "--file");
	fr_process_add_arg (comm->process, comm->e_filename);
	fr_process_end_command (comm->process);
	fr_process_start (comm->process);
}


static void
fr_command_cpio_extract (FRCommand  *comm,
			 GList      *file_list,
			 const char *dest_dir,
			 gboolean    overwrite,
			 gboolean    skip_older,
			 gboolean    junk_paths,
			 const char *password)
{
	GList *scan;

	fr_process_begin_command (comm->process, "cpio");
	if (dest_dir != NULL)
		fr_process_set_working_dir (comm->process, dest_dir);
	fr_process_add_arg (comm->process, "--extract");
	fr_process_add_arg (comm->process, "--force-local");
	fr_process_add_arg (comm->process, "--no-absolute-filenames");
	if (overwrite)
		fr_process_add_arg (comm->process, "--unconditional");
	fr_process_add_arg (comm->process, "--make-directories");
	fr_process_add_arg (comm->process, "--file");
	fr_process_add_arg (comm->process, comm->e_filename);
	for (scan = file_list; scan; scan = scan->next)
		fr_process_add_arg (comm->process, scan->data);
	fr_process_end_command (comm->process);
}


static void
fr_command_cpio_class_init (gpointer class,
			    gpointer class_data)
{
	GObjectClass   *gobject_class = G_OBJECT_CLASS (class);
	FRCommandClass *afc;

	parent_class = g_type_class_peek_parent (class);
	afc = (FRCommandClass *) class;

	gobject_class->finalize = fr_command_cpio_finalize;

	afc->list    = fr_command_cpio_list;
	afc->extract = fr_command_cpio_extract;
}


static void
fr_command_cpio_init (GTypeInstance *instance,
		      gpointer       g_class)
{
	FRCommand *comm = FR_COMMAND (instance);
	comm->propCanModify                = FALSE;
	comm->propAddCanUpdate             = FALSE;
	comm->propAddCanReplace            = FALSE;
	comm->propExtractCanAvoidOverwrite = TRUE;
	comm->propExtractCanSkipOlder      = FALSE;
	comm->propExtractCanJunkPaths      = FALSE;
	comm->propPassword                 = FALSE;
	comm->propTest                     = FALSE;
}


static void
fr_command_cpio_finalize (GObject *object)
{
	g_return_if_fail (object != NULL);
	g_return_if_fail (FR_IS_COMMAND_CPIO (object));

	if (G_OBJECT_CLASS (parent_class)->finalize)
		G_OBJECT_CLASS (parent_class)->finalize (object);
}


GType
fr_command_cpio_get_type (void)
{
	static gsize type_id = 0;

	if (g_once_init_enter (&type_id)) {
		static const GTypeInfo type_info = {
			sizeof (FRCommandCpioClass),
			NULL,
			NULL,
			fr_command_cpio_class_init,
			NULL,
			NULL,
			sizeof (FRCommandCpio),
			0,
			fr_command_cpio_init,
			NULL
		};
		GType type;

		type = g_type_register_static (FR_TYPE_COMMAND,
					       "FRCommandCpio",
					       &type_info,
					       0);
		g_once_init_leave (&type_id, type);
	}

	return type_id;
}


FRCommand *
fr_command_cpio_new (FRProcess  *process,
		     const char *filename)
{
	FRCommand *comm;

	if (!is_program_in_path ("cpio"))
		return NULL;

	comm = FR_COMMAND (g_object_new (FR_TYPE_COMMAND_CPIO, NULL));
	fr_command_construct (comm, process, filename);

	return comm;
}
