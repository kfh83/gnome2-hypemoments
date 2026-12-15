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

#ifndef __NAUTILUS_RECENT_H__
#define __NAUTILUS_RECENT_H__

#include <libnautilus-private/nautilus-file.h>
#include <libgnomevfs/gnome-vfs-mime-handlers.h>

/* Adds the file to the desktop's list of recent files, with the application that opened it. Without an
 * application, the entry opens the file with its default application. */
void nautilus_recent_add_file (NautilusFile            *file,
			       GnomeVFSMimeApplication *application);

#endif
