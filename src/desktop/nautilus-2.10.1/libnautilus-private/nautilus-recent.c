/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 * Copyright (C) 2002 James Willcox
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, 
 * Boston, MA 02111-1307, USA. 
 */

#include <config.h>
#include "nautilus-recent.h"

#include <gtk/gtk.h>
#include <libgnomevfs/gnome-vfs-uri.h>

#define DEFAULT_APP_EXEC "gnome-open %u"

void
nautilus_recent_add_file (NautilusFile *file,
			  GnomeVFSMimeApplication *application)
{
	GtkRecentData recent_data;
	GnomeVFSURI *vfs_uri;
	char *uri;

	uri = nautilus_file_get_uri (file);

	/* Only real gnome-vfs URIs go in the list, not ones such as trash: and x-nautilus-desktop: */
	vfs_uri = gnome_vfs_uri_new (uri);
	if (vfs_uri == NULL) {
		g_free (uri);
		return;
	}
	gnome_vfs_uri_unref (vfs_uri);

	recent_data.display_name = NULL;
	recent_data.description = NULL;
	recent_data.mime_type = nautilus_file_get_mime_type (file);
	recent_data.app_name = g_strdup (g_get_application_name ());
	if (application != NULL) {
		recent_data.app_exec = g_strdup (gnome_vfs_mime_application_get_exec (application));
	} else {
		recent_data.app_exec = g_strdup (DEFAULT_APP_EXEC);
	}
	recent_data.groups = NULL;
	recent_data.is_private = FALSE;

	gtk_recent_manager_add_full (gtk_recent_manager_get_default (), uri, &recent_data);

	g_free (recent_data.mime_type);
	g_free (recent_data.app_name);
	g_free (recent_data.app_exec);
	g_free (uri);
}
