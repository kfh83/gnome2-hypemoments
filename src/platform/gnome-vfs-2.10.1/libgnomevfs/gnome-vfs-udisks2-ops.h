/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/* gnome-vfs-udisks2-ops.h - mounting through UDisks2

   The Gnome Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Library General Public License as
   published by the Free Software Foundation; either version 2 of the
   License, or (at your option) any later version.

   The Gnome Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Library General Public License for more details.

   You should have received a copy of the GNU Library General Public
   License along with the Gnome Library; see the file COPYING.LIB.  If not,
   write to the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.
*/

#ifndef GNOME_VFS_UDISKS2_OPS_H
#define GNOME_VFS_UDISKS2_OPS_H

#include <glib.h>

G_BEGIN_DECLS

/* block is the D-Bus path of a block device. The calls wait for the service and
 * for the user's password, so make them outside the main thread. */
gboolean _gnome_vfs_udisks2_mount   (const char *block, GError **error);
gboolean _gnome_vfs_udisks2_unmount (const char *block, GError **error);

/* Unmounts everything on the medium first. */
gboolean _gnome_vfs_udisks2_eject   (const char *block, GError **error);

G_END_DECLS

#endif /* GNOME_VFS_UDISKS2_OPS_H */
