/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/* gnome-vfs-dns-sd-local.h - services on the local network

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

#ifndef GNOME_VFS_DNS_SD_LOCAL_H
#define GNOME_VFS_DNS_SD_LOCAL_H

#include "gnome-vfs-dns-sd.h"

G_BEGIN_DECLS

typedef struct GnomeVFSLocalBrowse  GnomeVFSLocalBrowse;
typedef struct GnomeVFSLocalResolve GnomeVFSLocalResolve;

typedef void (* GnomeVFSLocalBrowseCallback)  (GnomeVFSDNSSDServiceStatus  status,
					       const GnomeVFSDNSSDService *service,
					       gpointer                    data);
/* host and text belong to the caller. */
typedef void (* GnomeVFSLocalResolveCallback) (GnomeVFSResult              result,
					       const char                 *host,
					       int                         port,
					       const char                 *text,
					       int                         text_len,
					       gpointer                    data);

/* The callbacks run in the main loop. After stop or cancel they run no more,
 * and destroy_data runs in the main loop. A resolve ends with its callback,
 * and runs destroy_data then. A timeout of 0 waits for ever. */
GnomeVFSLocalBrowse  *_gnome_vfs_dns_sd_local_browse         (const char                   *type,
							      GnomeVFSLocalBrowseCallback   callback,
							      gpointer                      data,
							      GDestroyNotify                destroy_data);
void                  _gnome_vfs_dns_sd_local_stop_browse    (GnomeVFSLocalBrowse          *browse);
GnomeVFSLocalResolve *_gnome_vfs_dns_sd_local_resolve        (const char                   *name,
							      const char                   *type,
							      int                           timeout_msec,
							      GnomeVFSLocalResolveCallback  callback,
							      gpointer                      data,
							      GDestroyNotify                destroy_data);
void                  _gnome_vfs_dns_sd_local_cancel_resolve (GnomeVFSLocalResolve         *resolve);

/* Finds the services of several types at once. */
GnomeVFSResult        _gnome_vfs_dns_sd_local_browse_sync    (const char *const            *types,
							      int                           n_types,
							      int                           timeout_msec,
							      int                          *n_services,
							      GnomeVFSDNSSDService        **services);
GnomeVFSResult        _gnome_vfs_dns_sd_local_resolve_sync   (const char                   *name,
							      const char                   *type,
							      int                           timeout_msec,
							      char                        **host,
							      int                          *port,
							      char                        **text,
							      int                          *text_len);

G_END_DECLS

#endif /* GNOME_VFS_DNS_SD_LOCAL_H */
