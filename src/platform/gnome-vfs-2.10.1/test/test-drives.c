/* Prints and operates drives for check_drives.py.
 * usage: test-drives list | events | mount <drive> | unmount <drive> | eject <drive> */
#include <stdio.h>
#include <string.h>
#include <libgnomevfs/gnome-vfs.h>

static GMainLoop *loop;
static int status;

static void
print_drive (const char *event, GnomeVFSDrive *drive)
{
	char *name = gnome_vfs_drive_get_display_name (drive);
	char *icon = gnome_vfs_drive_get_icon (drive);
	char *uri = gnome_vfs_drive_get_activation_uri (drive);
	char *device = gnome_vfs_drive_get_device_path (drive);

	printf ("%s\t%s\t%s\t%s\t%s\t%d\t%d\n", event, name, device, icon, uri != NULL ? uri : "",
		gnome_vfs_drive_get_device_type (drive), gnome_vfs_drive_is_user_visible (drive));
	fflush (stdout);
	g_free (device);
	g_free (uri);
	g_free (icon);
	g_free (name);
}

static void
print_volume (const char *event, GnomeVFSVolume *volume)
{
	char *name = gnome_vfs_volume_get_display_name (volume);
	char *icon = gnome_vfs_volume_get_icon (volume);
	char *uri = gnome_vfs_volume_get_activation_uri (volume);
	char *device = gnome_vfs_volume_get_device_path (volume);
	GnomeVFSDrive *drive = gnome_vfs_volume_get_drive (volume);

	printf ("%s\t%s\t%s\t%s\t%s\t%d\t%d\t%d\n", event, name, device != NULL ? device : "", icon, uri,
		gnome_vfs_volume_get_device_type (volume), gnome_vfs_volume_is_user_visible (volume), drive != NULL);
	fflush (stdout);
	gnome_vfs_drive_unref (drive);
	g_free (device);
	g_free (uri);
	g_free (icon);
	g_free (name);
}

static void
drive_event (GnomeVFSVolumeMonitor *monitor, GnomeVFSDrive *drive, const char *event)
{
	print_drive (event, drive);
}

static void
volume_event (GnomeVFSVolumeMonitor *monitor, GnomeVFSVolume *volume, const char *event)
{
	print_volume (event, volume);
}

static void
done (gboolean succeeded, char *error, char *detailed_error, gpointer data)
{
	if (!succeeded) {
		printf ("%s\t%s\n", error, detailed_error);
		status = 1;
	}
	g_main_loop_quit (loop);
}

static GnomeVFSDrive *
find_drive (GnomeVFSVolumeMonitor *monitor, const char *name)
{
	GList *drives = gnome_vfs_volume_monitor_get_connected_drives (monitor);
	GnomeVFSDrive *found = NULL;
	GList *l;

	for (l = drives; l != NULL; l = l->next) {
		char *drive_name = gnome_vfs_drive_get_display_name (l->data);

		if (strcmp (drive_name, name) == 0)
			found = gnome_vfs_drive_ref (l->data);
		g_free (drive_name);
	}
	g_list_free_full (drives, (GDestroyNotify) gnome_vfs_drive_unref);
	if (found == NULL)
		g_error ("No drive %s", name);
	return found;
}

int
main (int argc, char **argv)
{
	GnomeVFSVolumeMonitor *monitor;
	GnomeVFSDrive *drive;
	GList *items, *l;

	if (!gnome_vfs_init ())
		return 2;
	monitor = gnome_vfs_get_volume_monitor ();
	loop = g_main_loop_new (NULL, FALSE);

	if (strcmp (argv[1], "list") == 0) {
		items = gnome_vfs_volume_monitor_get_connected_drives (monitor);
		for (l = items; l != NULL; l = l->next)
			print_drive ("drive", l->data);
		g_list_free_full (items, (GDestroyNotify) gnome_vfs_drive_unref);
		items = gnome_vfs_volume_monitor_get_mounted_volumes (monitor);
		for (l = items; l != NULL; l = l->next)
			print_volume ("volume", l->data);
		g_list_free_full (items, (GDestroyNotify) gnome_vfs_volume_unref);
	} else if (strcmp (argv[1], "events") == 0) {
		g_signal_connect (monitor, "drive_connected", G_CALLBACK (drive_event), (gpointer) "connected");
		g_signal_connect (monitor, "drive_disconnected", G_CALLBACK (drive_event), (gpointer) "disconnected");
		g_signal_connect (monitor, "volume_mounted", G_CALLBACK (volume_event), (gpointer) "mounted");
		g_signal_connect (monitor, "volume_unmounted", G_CALLBACK (volume_event), (gpointer) "unmounted");
		printf ("ready\n");
		fflush (stdout);
		g_main_loop_run (loop);
	} else {
		drive = find_drive (monitor, argv[2]);
		if (strcmp (argv[1], "mount") == 0)
			gnome_vfs_drive_mount (drive, done, NULL);
		else if (strcmp (argv[1], "unmount") == 0)
			gnome_vfs_drive_unmount (drive, done, NULL);
		else
			gnome_vfs_drive_eject (drive, done, NULL);
		g_main_loop_run (loop);
		print_drive ("drive", drive);
		gnome_vfs_drive_unref (drive);
	}

	g_main_loop_unref (loop);
	gnome_vfs_shutdown ();
	return status;
}
