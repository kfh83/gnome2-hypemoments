/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/* gnome-vfs-udisks2-mounts.h - drives and volumes that UDisks2 knows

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

#ifndef GNOME_VFS_UDISKS2_MOUNTS_H
#define GNOME_VFS_UDISKS2_MOUNTS_H

#include "gnome-vfs-volume-monitor-daemon.h"

G_BEGIN_DECLS

typedef void (* GnomeVFSUDisks2ChangedCallback) (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon);

/* Connects to the system bus. Without it the other functions do nothing.
 * changed runs in the main loop, also when the service starts or stops. */
void     _gnome_vfs_udisks2_init               (GnomeVFSVolumeMonitorDaemon    *volume_monitor_daemon,
						GnomeVFSUDisks2ChangedCallback  changed);
void     _gnome_vfs_udisks2_shutdown           (GnomeVFSVolumeMonitorDaemon    *volume_monitor_daemon);

/* TRUE when UDisks2 provides the drive for the device of an fstab line. */
gboolean _gnome_vfs_udisks2_has_fstab_device   (GnomeVFSVolumeMonitorDaemon    *volume_monitor_daemon,
						const char                     *fstab_device);

/* Call these in this order. fstab drives that UDisks2 took over or gave up
 * change in between, so no moment has two drives for one device. */
void     _gnome_vfs_udisks2_remove_old_drives  (GnomeVFSVolumeMonitorDaemon    *volume_monitor_daemon);
void     _gnome_vfs_udisks2_add_new_drives     (GnomeVFSVolumeMonitorDaemon    *volume_monitor_daemon);

gboolean _gnome_vfs_udisks2_has_device         (GnomeVFSVolumeMonitorDaemon    *volume_monitor_daemon,
						GnomeVFSVolume                 *volume);

/* Describes a volume that is not announced yet, and puts it in its drive.
 * Does nothing when UDisks2 does not know the volume's device. */
void     _gnome_vfs_udisks2_modify_volume      (GnomeVFSVolumeMonitorDaemon    *volume_monitor_daemon,
						GnomeVFSVolume                 *volume);

G_END_DECLS

#endif /* GNOME_VFS_UDISKS2_MOUNTS_H */
