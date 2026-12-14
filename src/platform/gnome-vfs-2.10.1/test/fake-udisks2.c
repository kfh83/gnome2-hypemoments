/* A UDisks2 service with made-up disks for check_drives.py. It mounts an empty
 * file system for a disk, so it needs its own mount namespace.
 * usage: fake-udisks2 <folder for mounts>, then one command per line on stdin. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <gio/gio.h>
#include <udisks/udisks.h>

#define ROOT "/org/freedesktop/UDisks2"

static GDBusObjectManagerServer *manager;
static GMainLoop *loop;
static const char *mount_folder;
static gboolean refuse;

static char *
get_path (const char *kind, const char *name)
{
	return g_strdup_printf (ROOT "/%s/%s", kind, name);
}

static void
answer (const char *text)
{
	printf ("%s\n", text);
	fflush (stdout);
}

static gboolean
handle_mount (UDisksFilesystem *filesystem, GDBusMethodInvocation *call, GVariant *options, const char *device)
{
	const char *points[] = { NULL, NULL };
	char *target;

	if (refuse) {
		g_dbus_method_invocation_return_dbus_error (call, "org.freedesktop.UDisks2.Error.NotAuthorized", "Not allowed here");
		return TRUE;
	}

	target = g_build_filename (mount_folder, strrchr (device, '/'), NULL);
	g_mkdir_with_parents (target, 0755);
	if (mount (device, target, "tmpfs", 0, "size=64k") != 0)
		g_error ("Cannot mount %s: %s", target, g_strerror (errno));
	points[0] = target;
	udisks_filesystem_set_mount_points (filesystem, points);
	udisks_filesystem_complete_mount (filesystem, call, target);
	g_free (target);
	return TRUE;
}

static gboolean
handle_unmount (UDisksFilesystem *filesystem, GDBusMethodInvocation *call, GVariant *options, const char *device)
{
	const char *none[] = { NULL };
	const gchar * const *points = udisks_filesystem_get_mount_points (filesystem);

	if (points == NULL || points[0] == NULL || umount (points[0]) != 0) {
		g_dbus_method_invocation_return_dbus_error (call, "org.freedesktop.UDisks2.Error.DeviceBusy", "The target is busy");
		return TRUE;
	}
	udisks_filesystem_set_mount_points (filesystem, none);
	udisks_filesystem_complete_unmount (filesystem, call);
	return TRUE;
}

static void set_disc (const char *kind);

static gboolean
handle_eject (UDisksDrive *drive, GDBusMethodInvocation *call, GVariant *options, const char *name)
{
	udisks_drive_complete_eject (drive, call);
	if (strcmp (name, "burner") == 0)
		set_disc ("none");
	printf ("ejected %s\n", name);
	fflush (stdout);
	return TRUE;
}

static UDisksDrive *
add_drive (const char *name, const char *bus, gboolean removable, const char *const *media)
{
	char *path = get_path ("drives", name);
	UDisksObjectSkeleton *object = udisks_object_skeleton_new (path);
	UDisksDrive *drive = udisks_drive_skeleton_new ();

	udisks_drive_set_vendor (drive, "Acme");
	udisks_drive_set_model (drive, name);
	udisks_drive_set_connection_bus (drive, bus);
	udisks_drive_set_media_removable (drive, removable);
	udisks_drive_set_ejectable (drive, removable);
	udisks_drive_set_media_compatibility (drive, media);
	g_signal_connect (drive, "handle-eject", G_CALLBACK (handle_eject), (gpointer) name);
	udisks_object_skeleton_set_drive (object, drive);
	g_dbus_object_manager_server_export (manager, G_DBUS_OBJECT_SKELETON (object));
	g_object_unref (object);
	g_free (path);
	return drive;
}

static UDisksFilesystem *
new_filesystem (const char *device)
{
	const char *none[] = { NULL };
	UDisksFilesystem *filesystem = udisks_filesystem_skeleton_new ();

	udisks_filesystem_set_mount_points (filesystem, none);
	g_signal_connect (filesystem, "handle-mount", G_CALLBACK (handle_mount), (gpointer) device);
	g_signal_connect (filesystem, "handle-unmount", G_CALLBACK (handle_unmount), (gpointer) device);
	return filesystem;
}

/* label is NULL for a block device without a file system. */
static UDisksObjectSkeleton *
add_block (const char *device, const char *drive, int minor_number, const char *label, gboolean is_system)
{
	char *path = get_path ("block_devices", device + strlen ("/dev/"));
	char *drive_path = get_path ("drives", drive);
	UDisksObjectSkeleton *object = udisks_object_skeleton_new (path);
	UDisksBlock *block = udisks_block_skeleton_new ();

	udisks_block_set_device (block, device);
	udisks_block_set_preferred_device (block, device);
	udisks_block_set_device_number (block, makedev (240, minor_number));
	udisks_block_set_drive (block, drive_path);
	udisks_block_set_size (block, 4000000000);
	udisks_block_set_hint_system (block, is_system);
	udisks_block_set_id_usage (block, label != NULL ? "filesystem" : "");
	udisks_block_set_id_label (block, label != NULL ? label : "");
	udisks_block_set_configuration (block, g_variant_new ("a(sa{sv})", NULL));
	udisks_object_skeleton_set_block (object, block);
	if (label != NULL) {
		UDisksFilesystem *filesystem = new_filesystem (device);
		UDisksPartition *partition = udisks_partition_skeleton_new ();

		udisks_object_skeleton_set_filesystem (object, filesystem);
		udisks_object_skeleton_set_partition (object, partition);
		g_object_unref (filesystem);
		g_object_unref (partition);
	}
	g_object_unref (block);
	g_free (drive_path);
	g_free (path);
	return object;
}

static void
export (UDisksObjectSkeleton *object)
{
	g_dbus_object_manager_server_export (manager, G_DBUS_OBJECT_SKELETON (object));
	g_object_unref (object);
}

static UDisksObjectSkeleton *
get_object (const char *kind, const char *name)
{
	char *path = get_path (kind, name);
	GDBusObject *object = g_dbus_object_manager_get_object (G_DBUS_OBJECT_MANAGER (manager), path);

	g_free (path);
	g_assert_nonnull (object);
	/* The manager keeps it alive. */
	g_object_unref (object);
	return UDISKS_OBJECT_SKELETON (object);
}

static void
remove_object (const char *kind, const char *name)
{
	char *path = get_path (kind, name);

	g_dbus_object_manager_server_unexport (manager, path);
	g_free (path);
}

static void
add_fixed_disk (void)
{
	const char *no_media[] = { NULL };
	const char *root[] = { "/", NULL };
	UDisksObjectSkeleton *object;

	g_object_unref (add_drive ("disk", "", FALSE, no_media));
	export (add_block ("/dev/fda1", "disk", 1, "Backup", TRUE));

	object = add_block ("/dev/fda2", "disk", 2, "Firmware", TRUE);
	udisks_block_set_hint_ignore (udisks_object_peek_block (UDISKS_OBJECT (object)), TRUE);
	export (object);

	object = add_block ("/dev/fda3", "disk", 3, "System", TRUE);
	udisks_filesystem_set_mount_points (udisks_object_peek_filesystem (UDISKS_OBJECT (object)), root);
	export (object);
}

static void
add_stick (void)
{
	const char *media[] = { "thumb", NULL };
	UDisksObjectSkeleton *object;
	UDisksPartitionTable *table;

	g_object_unref (add_drive ("stick", "usb", TRUE, media));
	object = add_block ("/dev/fdb", "stick", 16, NULL, FALSE);
	table = udisks_partition_table_skeleton_new ();
	udisks_object_skeleton_set_partition_table (object, table);
	g_object_unref (table);
	export (object);
	export (add_block ("/dev/fdb1", "stick", 17, "Photos/2005", FALSE));
	export (add_block ("/dev/fdb2", "stick", 18, "", FALSE));
}

static void
remove_stick (void)
{
	remove_object ("block_devices", "fdb2");
	remove_object ("block_devices", "fdb1");
	remove_object ("block_devices", "fdb");
	remove_object ("drives", "stick");
}

static void
add_burner (void)
{
	const char *media[] = { "optical_cd", "optical_cd_r", "optical_cd_rw", "optical_dvd", "optical_dvd_r", NULL };

	g_object_unref (add_drive ("burner", "", TRUE, media));
	export (add_block ("/dev/fr0", "burner", 32, NULL, FALSE));
}

static void
set_disc (const char *kind)
{
	UDisksDrive *drive = udisks_object_peek_drive (UDISKS_OBJECT (get_object ("drives", "burner")));
	UDisksObjectSkeleton *object = get_object ("block_devices", "fr0");
	UDisksBlock *block = udisks_object_peek_block (UDISKS_OBJECT (object));
	gboolean is_data = strcmp (kind, "data") == 0;
	UDisksFilesystem *filesystem = is_data ? new_filesystem ("/dev/fr0") : NULL;

	udisks_drive_set_media_available (drive, strcmp (kind, "none") != 0);
	udisks_drive_set_media (drive, strcmp (kind, "none") == 0 ? "" : "optical_cd_r");
	udisks_drive_set_optical_blank (drive, strcmp (kind, "blank") == 0);
	udisks_drive_set_optical_num_audio_tracks (drive, strcmp (kind, "audio") == 0 ? 9 : 0);
	udisks_drive_set_optical_num_data_tracks (drive, is_data ? 1 : 0);
	udisks_block_set_id_usage (block, is_data ? "filesystem" : "");
	udisks_block_set_id_label (block, is_data ? "Encyclopedia" : "");
	udisks_object_skeleton_set_filesystem (object, filesystem);
	g_clear_object (&filesystem);
}

/* Adds the fstab line that check_drives.py wrote for a disk. */
static void
set_fstab (const char *name, const char *folder)
{
	UDisksBlock *block = udisks_object_peek_block (UDISKS_OBJECT (get_object ("block_devices", name)));
	GVariantBuilder details, lines;
	char *device = g_strconcat ("/dev/", name, NULL);

	g_variant_builder_init (&details, G_VARIANT_TYPE_VARDICT);
	g_variant_builder_add (&details, "{sv}", "fsname", g_variant_new_bytestring (device));
	g_variant_builder_add (&details, "{sv}", "dir", g_variant_new_bytestring (folder));
	g_variant_builder_init (&lines, G_VARIANT_TYPE ("a(sa{sv})"));
	g_variant_builder_add (&lines, "(sa{sv})", "fstab", &details);
	udisks_block_set_configuration (block, g_variant_builder_end (&lines));
	g_free (device);
}

static gboolean
read_command (GIOChannel *channel, GIOCondition condition, gpointer data)
{
	char *line = NULL;
	char **words;

	if (g_io_channel_read_line (channel, &line, NULL, NULL, NULL) != G_IO_STATUS_NORMAL) {
		g_main_loop_quit (loop);
		return FALSE;
	}

	words = g_strsplit (g_strchomp (line), " ", 0);
	if (g_strcmp0 (words[0], "add-stick") == 0)
		add_stick ();
	else if (g_strcmp0 (words[0], "remove-stick") == 0)
		remove_stick ();
	else if (g_strcmp0 (words[0], "add-burner") == 0)
		add_burner ();
	else if (g_strcmp0 (words[0], "disc") == 0)
		set_disc (words[1]);
	else if (g_strcmp0 (words[0], "label") == 0)
		udisks_block_set_id_label (udisks_object_peek_block (UDISKS_OBJECT (get_object ("block_devices", words[1]))), words[2]);
	else if (g_strcmp0 (words[0], "fstab") == 0)
		set_fstab (words[1], words[2]);
	else if (g_strcmp0 (words[0], "refuse") == 0)
		refuse = TRUE;
	else
		g_error ("Unknown command %s", line);
	answer ("ok");
	g_strfreev (words);
	g_free (line);
	return TRUE;
}

static void
name_acquired (GDBusConnection *connection, const gchar *name, gpointer data)
{
	answer ("ready");
}

int
main (int argc, char **argv)
{
	GDBusConnection *connection;
	GIOChannel *channel;
	GError *error = NULL;

	mount_folder = argv[1];
	connection = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, &error);
	g_assert_no_error (error);

	manager = g_dbus_object_manager_server_new (ROOT);
	add_fixed_disk ();
	g_dbus_object_manager_server_set_connection (manager, connection);
	g_bus_own_name_on_connection (connection, "org.freedesktop.UDisks2", 0, name_acquired, NULL, NULL, NULL);

	channel = g_io_channel_unix_new (0);
	g_io_add_watch (channel, G_IO_IN | G_IO_HUP, read_command, NULL);
	loop = g_main_loop_new (NULL, FALSE);
	g_main_loop_run (loop);

	g_main_loop_unref (loop);
	g_io_channel_unref (channel);
	g_object_unref (manager);
	g_object_unref (connection);
	return 0;
}
