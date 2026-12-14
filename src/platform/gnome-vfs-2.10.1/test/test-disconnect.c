/* A drive that goes away lets go of all its volumes. */
#include <glib.h>
#include <libgnomevfs/gnome-vfs.h>
#include <libgnomevfs/gnome-vfs-volume-monitor-private.h>

static GnomeVFSVolume *
add_volume (GnomeVFSVolumeMonitor *monitor, GnomeVFSDrive *drive)
{
	GnomeVFSVolume *volume = g_object_new (GNOME_VFS_TYPE_VOLUME, NULL);

	volume->priv->volume_type = GNOME_VFS_VOLUME_TYPE_MOUNTPOINT;
	volume->priv->drive = drive;
	_gnome_vfs_drive_add_mounted_volume (drive, volume);
	_gnome_vfs_volume_monitor_mounted (monitor, volume);
	return volume;
}

int
main (void)
{
	GnomeVFSVolumeMonitor *monitor;
	GnomeVFSDrive *drive;
	GnomeVFSVolume *volumes[2];
	guint i;

	monitor = g_object_new (GNOME_VFS_TYPE_VOLUME_MONITOR, NULL);
	drive = g_object_new (GNOME_VFS_TYPE_DRIVE, NULL);
	_gnome_vfs_volume_monitor_connected (monitor, drive);
	for (i = 0; i < G_N_ELEMENTS (volumes); i++)
		volumes[i] = add_volume (monitor, drive);

	_gnome_vfs_volume_monitor_disconnected (monitor, drive);

	g_assert_false (gnome_vfs_drive_is_mounted (drive));
	for (i = 0; i < G_N_ELEMENTS (volumes); i++) {
		g_assert_null (gnome_vfs_volume_get_drive (volumes[i]));
		/* The monitor has the only other reference. */
		g_assert_cmpuint (G_OBJECT (volumes[i])->ref_count, ==, 2);
		gnome_vfs_volume_unref (volumes[i]);
	}

	gnome_vfs_drive_unref (drive);
	g_object_unref (monitor);
	return 0;
}
