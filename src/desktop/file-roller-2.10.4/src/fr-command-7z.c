/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

/*
 *  File-Roller
 *
 *  Copyright (C) 2004 Free Software Foundation, Inc.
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
#include "fr-command-7z.h"

static void fr_command_7z_class_init  (gpointer           class,
				       gpointer           class_data);
static void fr_command_7z_init        (GTypeInstance     *instance,
				       gpointer           g_class);
static void fr_command_7z_finalize    (GObject           *object);

/* Parent Class */

static FRCommandClass *parent_class = NULL;


/* -- list -- */

static time_t
mktime_from_string (char *date_s, 
		    char *time_s)
{
	struct tm   tm = {0, };
	char      **fields;

	tm.tm_isdst = -1;

	/* date */

	fields = g_strsplit (date_s, "-", 3);
	if (fields[0] != NULL) {
		tm.tm_year = atoi (fields[0]) - 1900;
		tm.tm_mon = atoi (fields[1]) - 1;
		tm.tm_mday = atoi (fields[2]);
	}
	g_strfreev (fields);

	/* time */

	fields = g_strsplit (time_s, ":", 3);
	if (fields[0] != NULL) {
		tm.tm_hour = atoi (fields[0]);
		if (fields[1] != NULL) {
			tm.tm_min = atoi (fields[1]);
			if (fields[2] != NULL)
				tm.tm_sec = atoi (fields[2]);
		}
	}
	g_strfreev (fields);

	return mktime (&tm);
}


static void
change_to_unix_dir_separator (char *path)
{
	char *c;
	
	for (c = path; *c != 0; c++)
		if (*c == '\\')
			*c = '/';
}


static void
eat_trailing_spaces (char *name)
{
	char *c = name + strlen (name) - 1;

	while ((*c == ' ') && (c != name)) {
		*c = 0;
		c--;
	}
}


static void
flush_cur_fdata (FRCommand7z *p7z_comm)
{
	FRCommand *comm = FR_COMMAND (p7z_comm);

	if (p7z_comm->cur_fdata == NULL)
		return;

	if (p7z_comm->is_dir ||
	    p7z_comm->cur_fdata->name == NULL ||
	    *p7z_comm->cur_fdata->name == '\0') {
		file_data_free (p7z_comm->cur_fdata);
	} else {
		comm->file_list = g_list_prepend (comm->file_list, p7z_comm->cur_fdata);
	}

	p7z_comm->cur_fdata = NULL;
	p7z_comm->is_dir = FALSE;
}


static void
list__end_func (gpointer data)
{
	flush_cur_fdata (FR_COMMAND_7Z (data));
}


static void
list__process_line (char     *line, 
		    gpointer  data)
{
	FRCommand   *comm = FR_COMMAND (data);
	FRCommand7z *p7z_comm = FR_COMMAND_7Z (comm);

	g_return_if_fail (line != NULL);

	if (! p7z_comm->list_started) {
		if (strncmp (line, "--------", 8) == 0) {
			p7z_comm->list_started = TRUE;
		}
		return;
	}

	if (*line == '\0') {
		flush_cur_fdata (p7z_comm);
		return;
	}

	if (strncmp (line, "Path = ", 7) == 0) {
		char *name_field;
		FileData *fdata;

		flush_cur_fdata (p7z_comm);

		fdata = file_data_new ();
		name_field = g_strdup (line + 7);
		eat_trailing_spaces (name_field);
		change_to_unix_dir_separator (name_field);

		if (*name_field == '/') {
			fdata->full_path = g_strdup (name_field);
			fdata->original_path = fdata->full_path;
		} else {
			fdata->full_path = g_strconcat ("/", name_field, NULL);
			fdata->original_path = fdata->full_path + 1;
		}
		g_free (name_field);

		fdata->link = NULL;
		fdata->name = g_strdup (file_name_from_path (fdata->full_path));
		fdata->path = remove_level_from_path (fdata->full_path);
		fdata->type = gnome_vfs_mime_type_from_name_or_default (fdata->name, GNOME_VFS_MIME_TYPE_UNKNOWN);

		p7z_comm->cur_fdata = fdata;
		p7z_comm->is_dir = FALSE;
	} else if (p7z_comm->cur_fdata != NULL) {
		if (strncmp (line, "Folder = ", 9) == 0) {
			if (line[9] == '+')
				p7z_comm->is_dir = TRUE;
		} else if (strncmp (line, "Attributes = ", 13) == 0) {
			if (line[13] == 'D' || strstr (line + 13, " d") != NULL)
				p7z_comm->is_dir = TRUE;
		} else if (strncmp (line, "Size = ", 7) == 0) {
			p7z_comm->cur_fdata->size = atol (line + 7);
		} else if (strncmp (line, "Modified = ", 11) == 0) {
			char **parts = g_strsplit (line + 11, " ", 2);
			if (parts != NULL && parts[0] != NULL && parts[1] != NULL) {
				p7z_comm->cur_fdata->modified = mktime_from_string (parts[0], parts[1]);
			}
			g_strfreev (parts);
		}
	}
}


static void
fr_command_7z_begin_command (FRCommand *comm)
{
	if (is_program_in_path ("7z"))
		fr_process_begin_command (comm->process, "7z");
	else if (is_program_in_path ("7zz"))
		fr_process_begin_command (comm->process, "7zz");
	else
		fr_process_begin_command (comm->process, "7za");
}


static void
fr_command_7z_list (FRCommand *comm)
{
	FRCommand7z *p7z_comm = FR_COMMAND_7Z (comm);

	p7z_comm->list_started = FALSE;
	p7z_comm->is_dir = FALSE;
	if (p7z_comm->cur_fdata != NULL) {
		file_data_free (p7z_comm->cur_fdata);
		p7z_comm->cur_fdata = NULL;
	}

	fr_process_set_out_line_func (FR_COMMAND (comm)->process, 
				      list__process_line,
				      comm);

	fr_command_7z_begin_command (comm);
	fr_process_set_end_func (comm->process, list__end_func, comm);
	fr_process_add_arg (comm->process, "l");
	fr_process_add_arg (comm->process, "-slt");
	fr_process_add_arg (comm->process, "-bd");
	fr_process_add_arg (comm->process, "-y");
	fr_process_add_arg (comm->process, comm->e_filename);
	fr_process_end_command (comm->process);
	fr_process_start (comm->process);
}


static void
fr_command_7z_add (FRCommand     *comm,
		   GList         *file_list,
		   const char    *base_dir,
		   gboolean       update,
		   const char    *password,
		   FRCompression  compression)
{
	GList *scan;

	fr_command_7z_begin_command (comm);

	if (base_dir != NULL) 
		fr_process_set_working_dir (comm->process, base_dir);

	if (update)
		fr_process_add_arg (comm->process, "u");
	else
		fr_process_add_arg (comm->process, "a");

	fr_process_add_arg (comm->process, "-bd");
	fr_process_add_arg (comm->process, "-y");

	switch (compression) {
	case FR_COMPRESSION_VERY_FAST:
		fr_process_add_arg (comm->process, "-mx=1"); break;
	case FR_COMPRESSION_FAST:
		fr_process_add_arg (comm->process, "-mx=5"); break;
	case FR_COMPRESSION_NORMAL:
		fr_process_add_arg (comm->process, "-mx=5"); break;
	case FR_COMPRESSION_MAXIMUM:
		fr_process_add_arg (comm->process, "-mx=7"); break;
	}

	fr_process_add_arg (comm->process, comm->e_filename);

	for (scan = file_list; scan; scan = scan->next) {
		char *filename = str_substitute ((char*) scan->data, "/", "\\\\");
		fr_process_add_arg (comm->process, filename);
		g_free (filename);
	}

	fr_process_end_command (comm->process);
}


static void
fr_command_7z_delete (FRCommand *comm,
		      GList     *file_list)
{
	GList *scan;

	fr_command_7z_begin_command (comm);
	fr_process_add_arg (comm->process, "d");
	fr_process_add_arg (comm->process, "-bd");
	fr_process_add_arg (comm->process, "-y");

	fr_process_add_arg (comm->process, comm->e_filename);

	for (scan = file_list; scan; scan = scan->next) {
		char *filename = str_substitute ((char*) scan->data, "/", "\\\\");
		fr_process_add_arg (comm->process, filename);
		g_free (filename);
	}

	fr_process_end_command (comm->process);
}


static void
fr_command_7z_extract (FRCommand  *comm,
		       GList      *file_list,
		       const char *dest_dir,
		       gboolean    overwrite,
		       gboolean    skip_older,
		       gboolean    junk_paths,
		       const char *password)
{
	GList *scan;

	fr_command_7z_begin_command (comm);

	if (junk_paths)
		fr_process_add_arg (comm->process, "e");
	else
		fr_process_add_arg (comm->process, "x");

	fr_process_add_arg (comm->process, "-bd");
	fr_process_add_arg (comm->process, "-y");
	
	if (dest_dir != NULL) {
		char *e_dest_dir = fr_command_escape (comm, dest_dir);
		char *opt = g_strconcat ("-o", e_dest_dir, NULL);
		fr_process_add_arg (comm->process, opt);
		g_free (opt);
		g_free (e_dest_dir);
	}

	fr_process_add_arg (comm->process, comm->e_filename);

	for (scan = file_list; scan; scan = scan->next) {
		char *filename = str_substitute ((char*) scan->data, "/", "\\\\");
		fr_process_add_arg (comm->process, filename);
		g_free (filename);
	}

	fr_process_end_command (comm->process);
}


static void
fr_command_7z_test (FRCommand   *comm,
		    const char  *password)
{
	fr_command_7z_begin_command (comm);
	fr_process_add_arg (comm->process, "t");
	fr_process_add_arg (comm->process, "-bd");
	fr_process_add_arg (comm->process, "-y");
	fr_process_add_arg (comm->process, comm->e_filename);
	fr_process_end_command (comm->process);
}


static void 
fr_command_7z_class_init (gpointer class,
			  gpointer class_data)
{
        GObjectClass   *gobject_class = G_OBJECT_CLASS (class);
        FRCommandClass *afc;

        parent_class = g_type_class_peek_parent (class);
	afc = (FRCommandClass*) class;

	gobject_class->finalize = fr_command_7z_finalize;

        afc->list           = fr_command_7z_list;
	afc->add            = fr_command_7z_add;
	afc->delete         = fr_command_7z_delete;
	afc->extract        = fr_command_7z_extract;
	afc->test           = fr_command_7z_test;
}

 
static void 
fr_command_7z_init (GTypeInstance *instance,
		    gpointer       g_class)
{
	FRCommand *comm = FR_COMMAND (instance);
	comm->propAddCanUpdate             = TRUE; 
	comm->propAddCanReplace            = TRUE; 
	comm->propExtractCanAvoidOverwrite = FALSE;
	comm->propExtractCanSkipOlder      = FALSE;
	comm->propExtractCanJunkPaths      = TRUE;
	comm->propPassword                 = FALSE;
	comm->propTest                     = TRUE;
}


static void 
fr_command_7z_finalize (GObject *object)
{
	FRCommand7z *p7z_comm;

        g_return_if_fail (object != NULL);
        g_return_if_fail (FR_IS_COMMAND_7Z (object));

	p7z_comm = FR_COMMAND_7Z (object);
	if (p7z_comm->cur_fdata != NULL) {
		file_data_free (p7z_comm->cur_fdata);
		p7z_comm->cur_fdata = NULL;
	}

	/* Chain up */
        if (G_OBJECT_CLASS (parent_class)->finalize)
		G_OBJECT_CLASS (parent_class)->finalize (object);
}


GType
fr_command_7z_get_type (void)
{
        static gsize type_id = 0;

        if (g_once_init_enter (&type_id)) {
                static const GTypeInfo type_info = {
			sizeof (FRCommand7zClass),
			NULL,
			NULL,
			fr_command_7z_class_init,
			NULL,
			NULL,
			sizeof (FRCommand7z),
			0,
			fr_command_7z_init,
			NULL
		};
		GType type;

		type = g_type_register_static (FR_TYPE_COMMAND,
					       "FRCommand7z",
					       &type_info,
					       0);
		g_once_init_leave (&type_id, type);
        }

        return type_id;
}


FRCommand *
fr_command_7z_new (FRProcess  *process,
		   const char *filename)
{
	FRCommand *comm;

	if ((!is_program_in_path ("7z")) &&
	    (!is_program_in_path ("7zz")) &&
	    (!is_program_in_path ("7za"))) {
		return NULL;
	}

	comm = FR_COMMAND (g_object_new (FR_TYPE_COMMAND_7Z, NULL));
	if (file_extension_is (filename, ".iso") ||
	    file_extension_is (filename, ".cab") ||
	    file_extension_is (filename, ".rar") ||
	    file_extension_is (filename, ".cbr")) {
		comm->propCanModify = FALSE;
	}
	fr_command_construct (comm, process, filename);

	return comm;
}
