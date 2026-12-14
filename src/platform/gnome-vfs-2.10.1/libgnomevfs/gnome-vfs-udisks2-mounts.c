/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/* gnome-vfs-udisks2-mounts.c - drives and volumes that UDisks2 knows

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

#include <config.h>

#include "gnome-vfs-udisks2-mounts.h"

#ifdef HAVE_UDISKS2

#include <string.h>
#include <gio/gunixmounts.h>
#include <udisks/udisks.h>

#include "gnome-vfs-i18n.h"
#include "gnome-vfs-utils.h"
#include "gnome-vfs-volume-monitor-private.h"

/************************* what UDisks2 knows ***********************************/

static gboolean
drive_takes (UDisksDrive *drive, const char *media)
{
	const gchar * const *compatible;

	if (drive == NULL)
		return FALSE;

	compatible = udisks_drive_get_media_compatibility (drive);
	for (; compatible != NULL && *compatible != NULL; compatible++)
		if (g_str_has_prefix (*compatible, media))
			return TRUE;
	return FALSE;
}

/* A value of the block's fstab line, or NULL. */
static char *
dup_fstab_value (UDisksBlock *block, const char *key)
{
	GVariantIter iter;
	const char *type;
	GVariant *details;
	char *value = NULL;

	g_variant_iter_init (&iter, udisks_block_get_configuration (block));
	while (value == NULL && g_variant_iter_next (&iter, "(&s@a{sv})", &type, &details)) {
		if (strcmp (type, "fstab") == 0)
			g_variant_lookup (details, key, "^ay", &value);
		g_variant_unref (details);
	}
	return value;
}

static gboolean
is_on_system_path (UDisksObject *object)
{
	UDisksFilesystem *filesystem = udisks_object_peek_filesystem (object);
	const gchar * const *path;
	char *fstab_path;
	gboolean result;

	path = filesystem != NULL ? udisks_filesystem_get_mount_points (filesystem) : NULL;
	for (; path != NULL && *path != NULL; path++)
		if (g_unix_is_mount_path_system_internal (*path))
			return TRUE;

	fstab_path = dup_fstab_value (udisks_object_peek_block (object), "dir");
	result = fstab_path != NULL && g_unix_is_mount_path_system_internal (fstab_path);
	g_free (fstab_path);
	return result;
}

/* Mountable filesystems have a drive, and so do removable-media drives with
 * nothing mountable in them. */
static gboolean
should_have_drive (UDisksClient *client, UDisksObject *object)
{
	UDisksBlock *block = udisks_object_peek_block (object);
	UDisksDrive *drive;
	const char *usage;
	gboolean result;

	if (block == NULL || udisks_block_get_hint_ignore (block))
		return FALSE;

	if (udisks_object_peek_filesystem (object) != NULL)
		return !is_on_system_path (object);

	usage = udisks_block_get_id_usage (block);
	if (udisks_object_peek_partition (object) != NULL ||
	    udisks_object_peek_partition_table (object) != NULL ||
	    g_strcmp0 (usage, "crypto") == 0 || g_strcmp0 (usage, "raid") == 0)
		return FALSE;

	drive = udisks_client_get_drive_for_block (client, block);
	result = drive != NULL && udisks_drive_get_media_removable (drive);
	g_clear_object (&drive);
	return result;
}

static GList *
get_objects (UDisksClient *client)
{
	return g_dbus_object_manager_get_objects (udisks_client_get_object_manager (client));
}

static UDisksObject *
find_object_for_device (UDisksClient *client, const char *device_path, dev_t unix_device)
{
	UDisksObject *found = NULL;
	UDisksBlock *block;
	GList *objects, *l;

	block = unix_device != 0 ? udisks_client_get_block_for_dev (client, unix_device) : NULL;
	if (block != NULL) {
		found = UDISKS_OBJECT (g_dbus_interface_dup_object (G_DBUS_INTERFACE (block)));
		g_object_unref (block);
		return found;
	}

	objects = get_objects (client);
	for (l = objects; l != NULL && found == NULL; l = l->next) {
		block = udisks_object_peek_block (l->data);
		if (block != NULL &&
		    (g_strcmp0 (udisks_block_get_device (block), device_path) == 0 ||
		     g_strcmp0 (udisks_block_get_preferred_device (block), device_path) == 0 ||
		     (udisks_block_get_symlinks (block) != NULL &&
		      g_strv_contains (udisks_block_get_symlinks (block), device_path))))
			found = g_object_ref (l->data);
	}
	g_list_free_full (objects, g_object_unref);
	return found;
}

/************************* how it is shown ***********************************/

static GnomeVFSDeviceType
get_device_type (UDisksObject *object, UDisksDrive *drive)
{
	if (udisks_object_peek_loop (object) != NULL)
		return GNOME_VFS_DEVICE_TYPE_LOOPBACK;
	if (drive_takes (drive, "optical"))
		return GNOME_VFS_DEVICE_TYPE_CDROM;
	if (drive_takes (drive, "floppy_zip"))
		return GNOME_VFS_DEVICE_TYPE_ZIP;
	if (drive_takes (drive, "floppy_jaz"))
		return GNOME_VFS_DEVICE_TYPE_JAZ;
	if (drive_takes (drive, "floppy"))
		return GNOME_VFS_DEVICE_TYPE_FLOPPY;
	if (drive_takes (drive, "flash"))
		return GNOME_VFS_DEVICE_TYPE_MEMORY_STICK;
	return GNOME_VFS_DEVICE_TYPE_HARDDRIVE;
}

static const char *
get_bus (UDisksDrive *drive)
{
	const char *bus = drive != NULL ? udisks_drive_get_connection_bus (drive) : NULL;

	return bus != NULL ? bus : "";
}

static const char *
get_drive_icon (UDisksDrive *drive)
{
	if (strcmp (get_bus (drive), "usb") == 0)
		return "gnome-dev-removable-usb";
	if (strcmp (get_bus (drive), "ieee1394") == 0)
		return "gnome-dev-removable-1394";
	return "gnome-dev-removable";
}

static const char *
get_volume_icon (UDisksDrive *drive, GnomeVFSDeviceType type)
{
	switch (type) {
	case GNOME_VFS_DEVICE_TYPE_CDROM:
		return g_str_has_prefix (udisks_drive_get_media (drive), "optical_dvd")
			? "gnome-dev-dvd" : "gnome-dev-cdrom";
	case GNOME_VFS_DEVICE_TYPE_FLOPPY:
		return "gnome-dev-floppy";
	case GNOME_VFS_DEVICE_TYPE_ZIP:
		return "gnome-dev-zipdisk";
	case GNOME_VFS_DEVICE_TYPE_JAZ:
		return "gnome-dev-jazdisk";
	case GNOME_VFS_DEVICE_TYPE_MEMORY_STICK:
		if (drive_takes (drive, "flash_cf"))
			return "gnome-dev-media-cf";
		if (drive_takes (drive, "flash_ms"))
			return "gnome-dev-media-ms";
		if (drive_takes (drive, "flash_sm"))
			return "gnome-dev-media-sm";
		if (drive_takes (drive, "flash_sd") || drive_takes (drive, "flash_mmc"))
			return "gnome-dev-media-sdmmc";
		return "gnome-dev-memory";
	default:
		if (strcmp (get_bus (drive), "usb") == 0)
			return "gnome-dev-harddisk-usb";
		if (strcmp (get_bus (drive), "ieee1394") == 0)
			return "gnome-dev-harddisk-1394";
		return "gnome-dev-harddisk";
	}
}

static char *
get_volume_name (UDisksBlock *block)
{
	const char *label = udisks_block_get_hint_name (block);
	char *name, *size;

	if (label == NULL || label[0] == 0)
		label = udisks_block_get_id_label (block);
	if (label != NULL && label[0] != 0) {
		/* The name may become a file name on the desktop. */
		return g_strdelimit (g_strchomp (g_strdup (label)), "/", '-');
	}

	size = g_format_size (udisks_block_get_size (block));
	name = g_strdup_printf (_("[!] %s Volume"), size);
	g_free (size);
	return name;
}

static char *
get_optical_drive_name (UDisksDrive *drive)
{
	const char *cd, *dvd;

	cd = drive_takes (drive, "optical_cd_rw") ? _("CD-RW")
		: drive_takes (drive, "optical_cd_r") ? _("CD-R")
		: _("CD-ROM");
	dvd = drive_takes (drive, "optical_dvd_rw") || drive_takes (drive, "optical_dvd_plus_rw") ? _("DVD-RW")
		: drive_takes (drive, "optical_dvd_ram") ? _("DVD-RAM")
		: drive_takes (drive, "optical_dvd_r") || drive_takes (drive, "optical_dvd_plus_r") ? _("DVD-R")
		: drive_takes (drive, "optical_dvd") ? _("DVD-ROM")
		: NULL;
	return dvd != NULL ? g_strconcat (cd, "/", dvd, NULL) : g_strdup (cd);
}

/* Drives for exchangeable media are named by what they take, other drives by
 * what is on them. */
static char *
get_drive_name (UDisksObject *object, UDisksDrive *drive)
{
	UDisksBlock *block = udisks_object_peek_block (object);
	char *name;

	if (udisks_object_peek_partition (object) == NULL) {
		switch (get_device_type (object, drive)) {
		case GNOME_VFS_DEVICE_TYPE_CDROM:
			return get_optical_drive_name (drive);
		case GNOME_VFS_DEVICE_TYPE_FLOPPY:
			return g_strdup (_("Floppy"));
		case GNOME_VFS_DEVICE_TYPE_ZIP:
			return g_strdup (_("Zip Drive"));
		case GNOME_VFS_DEVICE_TYPE_MEMORY_STICK:
			if (drive_takes (drive, "flash_cf"))
				return g_strdup (_("CF"));
			if (drive_takes (drive, "flash_ms"))
				return g_strdup (_("Memory Stick"));
			if (drive_takes (drive, "flash_sm"))
				return g_strdup (_("Smart Media"));
			if (drive_takes (drive, "flash_sd") || drive_takes (drive, "flash_mmc"))
				return g_strdup (_("SD/MMC"));
			break;
		default:
			break;
		}
	}

	if (udisks_object_peek_filesystem (object) != NULL || drive == NULL)
		return get_volume_name (block);

	name = g_strstrip (g_strconcat (udisks_drive_get_vendor (drive), " ", udisks_drive_get_model (drive), NULL));
	if (name[0] == 0) {
		g_free (name);
		name = g_strdup (strcmp (get_bus (drive), "usb") == 0 ? _("USB Drive") : _("Disk"));
	}
	return name;
}

/* TRUE when display_name is name, or name with the number that keeps names apart. */
static gboolean
is_numbered_name (const char *display_name, const char *name)
{
	if (!g_str_has_prefix (display_name, name))
		return FALSE;
	display_name += strlen (name);
	return display_name[0] == 0 || g_str_has_prefix (display_name, " (");
}

/************************* drives ***********************************/

static gboolean
drive_is_current (UDisksClient *client, GnomeVFSDrive *drive)
{
	UDisksObject *object;
	UDisksDrive *udisks_drive;
	char *name;
	gboolean result = FALSE;

	object = udisks_client_get_object (client, drive->priv->hal_udi);
	if (object != NULL && should_have_drive (client, object)) {
		udisks_drive = udisks_client_get_drive_for_block (client, udisks_object_peek_block (object));
		name = get_drive_name (object, udisks_drive);
		result = is_numbered_name (drive->priv->display_name, name);
		g_free (name);
		g_clear_object (&udisks_drive);
	}
	g_clear_object (&object);
	return result;
}

/* Blank discs and audio CDs are never mounted, so they are not in the mount table. */
static char *
dup_disc_uri (UDisksBlock *block, UDisksDrive *drive)
{
	if (drive == NULL || !drive_takes (drive, "optical") || !udisks_drive_get_media_available (drive))
		return NULL;
	if (udisks_drive_get_optical_blank (drive))
		return g_strdup ("burn:///");
	if (udisks_drive_get_optical_num_audio_tracks (drive) > 0 &&
	    udisks_drive_get_optical_num_data_tracks (drive) == 0)
		return g_strconcat ("cdda://", udisks_block_get_device (block), NULL);
	return NULL;
}

static void
update_disc_volume (GnomeVFSVolumeMonitor *volume_monitor, GnomeVFSDrive *drive,
		    UDisksBlock *block, UDisksDrive *udisks_drive)
{
	GnomeVFSVolume *volume;
	gboolean is_audio;
	char *uri;

	uri = udisks_drive != NULL ? dup_disc_uri (block, udisks_drive) : NULL;

	volume = gnome_vfs_drive_get_mounted_volume (drive);
	if (volume != NULL) {
		const char *old_uri = volume->priv->activation_uri;
		gboolean is_same = g_strcmp0 (old_uri, uri) == 0;

		if (!is_same && (g_str_has_prefix (old_uri, "burn:") || g_str_has_prefix (old_uri, "cdda:")))
			_gnome_vfs_volume_monitor_unmounted (volume_monitor, volume);
		gnome_vfs_volume_unref (volume);
		if (is_same) {
			g_free (uri);
			return;
		}
	}
	if (uri == NULL)
		return;

	is_audio = g_str_has_prefix (uri, "cdda:");
	volume = g_object_new (GNOME_VFS_TYPE_VOLUME, NULL);
	volume->priv->volume_type = GNOME_VFS_VOLUME_TYPE_MOUNTPOINT;
	volume->priv->device_type = is_audio ? GNOME_VFS_DEVICE_TYPE_AUDIO_CD : GNOME_VFS_DEVICE_TYPE_CDROM;
	volume->priv->hal_udi = g_strdup (drive->priv->hal_udi);
	volume->priv->device_path = g_strdup (drive->priv->device_path);
	volume->priv->unix_device = udisks_block_get_device_number (block);
	volume->priv->activation_uri = uri;
	volume->priv->display_name = _gnome_vfs_volume_monitor_uniquify_volume_name (
		volume_monitor, is_audio ? _("Audio CD") : _("[!] Blank Disc"));
	volume->priv->icon = g_strdup (is_audio ? "gnome-dev-cdrom-audio"
				       : get_volume_icon (udisks_drive, GNOME_VFS_DEVICE_TYPE_CDROM));
	volume->priv->is_read_only = TRUE;
	volume->priv->is_user_visible = TRUE;

	volume->priv->drive = drive;
	_gnome_vfs_drive_add_mounted_volume (drive, volume);
	_gnome_vfs_volume_monitor_mounted (volume_monitor, volume);
	gnome_vfs_volume_unref (volume);
}

static GnomeVFSDrive *
create_drive (GnomeVFSVolumeMonitor *volume_monitor, UDisksObject *object, UDisksDrive *udisks_drive)
{
	UDisksBlock *block = udisks_object_peek_block (object);
	GnomeVFSDrive *drive;
	GList *l;
	char *name, *fstab_path;

	drive = g_object_new (GNOME_VFS_TYPE_DRIVE, NULL);
	drive->priv->hal_udi = g_strdup (g_dbus_object_get_object_path (G_DBUS_OBJECT (object)));
	drive->priv->device_path = g_strdup (udisks_block_get_preferred_device (block));
	drive->priv->device_type = get_device_type (object, udisks_drive);
	drive->priv->icon = g_strdup (get_drive_icon (udisks_drive));
	drive->priv->must_eject_at_unmount = drive_takes (udisks_drive, "optical")
		|| drive_takes (udisks_drive, "floppy_zip")
		|| drive_takes (udisks_drive, "floppy_jaz");
	drive->priv->is_user_visible = TRUE;
	drive->priv->is_connected = TRUE;

	name = get_drive_name (object, udisks_drive);
	drive->priv->display_name = _gnome_vfs_volume_monitor_uniquify_drive_name (volume_monitor, name);
	g_free (name);

	fstab_path = dup_fstab_value (block, "dir");
	if (fstab_path != NULL && fstab_path[0] == '/')
		drive->priv->activation_uri = gnome_vfs_get_uri_from_local_path (fstab_path);
	g_free (fstab_path);

	for (l = volume_monitor->priv->mtab_volumes; l != NULL; l = l->next) {
		GnomeVFSVolume *volume = l->data;

		if (volume->priv->drive == NULL &&
		    g_strcmp0 (volume->priv->hal_udi, drive->priv->hal_udi) == 0) {
			_gnome_vfs_drive_add_mounted_volume (drive, volume);
			_gnome_vfs_volume_set_drive (volume, drive);
		}
	}
	return drive;
}

void
_gnome_vfs_udisks2_remove_old_drives (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon)
{
	GnomeVFSVolumeMonitor *volume_monitor = GNOME_VFS_VOLUME_MONITOR (volume_monitor_daemon);
	GList *drives, *l;

	if (volume_monitor_daemon->udisks_client == NULL)
		return;

	drives = gnome_vfs_volume_monitor_get_connected_drives (volume_monitor);
	for (l = drives; l != NULL; l = l->next) {
		GnomeVFSDrive *drive = l->data;

		if (drive->priv->hal_udi != NULL &&
		    !drive_is_current (volume_monitor_daemon->udisks_client, drive)) {
			update_disc_volume (volume_monitor, drive, NULL, NULL);
			_gnome_vfs_volume_monitor_disconnected (volume_monitor, drive);
		}
		gnome_vfs_drive_unref (drive);
	}
	g_list_free (drives);
}

void
_gnome_vfs_udisks2_add_new_drives (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon)
{
	GnomeVFSVolumeMonitor *volume_monitor = GNOME_VFS_VOLUME_MONITOR (volume_monitor_daemon);
	UDisksClient *client = volume_monitor_daemon->udisks_client;
	GList *objects, *l;

	if (client == NULL)
		return;

	objects = get_objects (client);
	for (l = objects; l != NULL; l = l->next) {
		UDisksObject *object = l->data;
		UDisksDrive *udisks_drive;
		GnomeVFSDrive *drive;

		if (!should_have_drive (client, object))
			continue;

		udisks_drive = udisks_client_get_drive_for_block (client, udisks_object_peek_block (object));
		drive = _gnome_vfs_volume_monitor_find_drive_by_hal_udi (
			volume_monitor, g_dbus_object_get_object_path (G_DBUS_OBJECT (object)));
		if (drive == NULL) {
			drive = create_drive (volume_monitor, object, udisks_drive);
			_gnome_vfs_volume_monitor_connected (volume_monitor, drive);
			/* The monitor has its own reference. */
			gnome_vfs_drive_unref (drive);
		}
		update_disc_volume (volume_monitor, drive, udisks_object_peek_block (object), udisks_drive);
		g_clear_object (&udisks_drive);
	}
	g_list_free_full (objects, g_object_unref);
}

gboolean
_gnome_vfs_udisks2_has_fstab_device (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
				     const char *fstab_device)
{
	UDisksClient *client = volume_monitor_daemon->udisks_client;
	GList *objects, *l;
	gboolean found = FALSE;

	if (client == NULL)
		return FALSE;

	objects = get_objects (client);
	for (l = objects; l != NULL && !found; l = l->next) {
		UDisksBlock *block = udisks_object_peek_block (l->data);
		char *device = block != NULL ? dup_fstab_value (block, "fsname") : NULL;

		found = g_strcmp0 (device, fstab_device) == 0 && device != NULL
			&& should_have_drive (client, l->data);
		g_free (device);
	}
	g_list_free_full (objects, g_object_unref);
	return found;
}

/************************* volumes ***********************************/

gboolean
_gnome_vfs_udisks2_has_device (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
			       GnomeVFSVolume *volume)
{
	UDisksObject *object;

	if (volume_monitor_daemon->udisks_client == NULL)
		return FALSE;

	object = find_object_for_device (volume_monitor_daemon->udisks_client,
					 volume->priv->device_path, volume->priv->unix_device);
	if (object == NULL)
		return FALSE;
	g_object_unref (object);
	return TRUE;
}

void
_gnome_vfs_udisks2_modify_volume (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
				  GnomeVFSVolume *volume)
{
	GnomeVFSVolumeMonitor *volume_monitor = GNOME_VFS_VOLUME_MONITOR (volume_monitor_daemon);
	UDisksClient *client = volume_monitor_daemon->udisks_client;
	UDisksObject *object;
	UDisksBlock *block;
	UDisksDrive *udisks_drive;
	GnomeVFSDrive *drive;
	gboolean is_system;
	char *name, *path;

	if (client == NULL)
		return;

	object = find_object_for_device (client, volume->priv->device_path, volume->priv->unix_device);
	if (object == NULL)
		return;

	block = udisks_object_peek_block (object);
	udisks_drive = udisks_client_get_drive_for_block (client, block);
	volume->priv->hal_udi = g_strdup (g_dbus_object_get_object_path (G_DBUS_OBJECT (object)));
	volume->priv->device_type = get_device_type (object, udisks_drive);

	path = gnome_vfs_get_local_path_from_uri (volume->priv->activation_uri);
	is_system = udisks_block_get_hint_ignore (block)
		|| (path != NULL && g_unix_is_mount_path_system_internal (path));
	g_free (path);

	/* Only what the user plugs in or inserts shows on the desktop. */
	volume->priv->is_user_visible = !is_system && !udisks_block_get_hint_system (block);

	g_free (volume->priv->icon);
	volume->priv->icon = g_strdup (get_volume_icon (udisks_drive, volume->priv->device_type));

	/* A system path already has a name that says more than a label. */
	if (!is_system) {
		name = get_volume_name (block);
		g_free (volume->priv->display_name);
		volume->priv->display_name = _gnome_vfs_volume_monitor_uniquify_volume_name (volume_monitor, name);
		g_free (name);
	}

	if (volume->priv->drive == NULL) {
		drive = _gnome_vfs_volume_monitor_find_drive_by_hal_udi (volume_monitor, volume->priv->hal_udi);
		if (drive != NULL) {
			volume->priv->drive = drive;
			_gnome_vfs_drive_add_mounted_volume (drive, volume);
		}
	}

	g_clear_object (&udisks_drive);
	g_object_unref (object);
}

/************************* connection ***********************************/

void
_gnome_vfs_udisks2_init (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
			 GnomeVFSUDisks2ChangedCallback changed)
{
	GError *error = NULL;

	volume_monitor_daemon->udisks_client = udisks_client_new_sync (NULL, &error);
	if (volume_monitor_daemon->udisks_client == NULL) {
		g_message (_("[!] Cannot connect to UDisks2, so only mounted volumes and fstab drives are shown: %s"),
			   error->message);
		g_error_free (error);
		return;
	}

	g_signal_connect_swapped (volume_monitor_daemon->udisks_client, "changed",
				  G_CALLBACK (changed), volume_monitor_daemon);
}

void
_gnome_vfs_udisks2_shutdown (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon)
{
	if (volume_monitor_daemon->udisks_client != NULL) {
		g_signal_handlers_disconnect_by_data (volume_monitor_daemon->udisks_client, volume_monitor_daemon);
		g_clear_object (&volume_monitor_daemon->udisks_client);
	}
}

#else /* HAVE_UDISKS2 */

void
_gnome_vfs_udisks2_init (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
			 GnomeVFSUDisks2ChangedCallback changed)
{
}

void
_gnome_vfs_udisks2_shutdown (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon)
{
}

gboolean
_gnome_vfs_udisks2_has_fstab_device (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
				     const char *fstab_device)
{
	return FALSE;
}

void
_gnome_vfs_udisks2_remove_old_drives (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon)
{
}

void
_gnome_vfs_udisks2_add_new_drives (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon)
{
}

void
_gnome_vfs_udisks2_modify_volume (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
				  GnomeVFSVolume *volume)
{
}

gboolean
_gnome_vfs_udisks2_has_device (GnomeVFSVolumeMonitorDaemon *volume_monitor_daemon,
			       GnomeVFSVolume *volume)
{
	return FALSE;
}

#endif /* HAVE_UDISKS2 */
