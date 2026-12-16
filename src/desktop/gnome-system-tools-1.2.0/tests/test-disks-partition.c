#include <config.h>
#include <glib.h>
#include <glib-object.h>
#include "disks-partition.h"
#include "disks-gui.h"
#include "transfer.h"

void
gst_disks_gui_setup_partition_properties (GstDisksPartition *part)
{
	(void) part;
}

void
gst_disks_mount_partition (GstDisksPartition *part)
{
	(void) part;
}

gboolean
gst_disks_format_partition (GstDisksPartition *part, GstPartitionTypeFs fs_type)
{
	(void) part;
	(void) fs_type;
	return FALSE;
}

int
main (void)
{
	struct {
		const gchar *name;
		GstPartitionTypeFs expected;
		const gchar *canonical;
	} cases[] = {
		{ "ext2",     PARTITION_TYPE_EXT2,     "ext2" },
		{ "ext3",     PARTITION_TYPE_EXT3,     "ext3" },
		{ "ext4",     PARTITION_TYPE_EXT4,     "ext4" },
		{ "ext4dev",  PARTITION_TYPE_EXT4,     "ext4" },
		{ "btrfs",    PARTITION_TYPE_BTRFS,    "btrfs" },
		{ "f2fs",     PARTITION_TYPE_F2FS,     "f2fs" },
		{ "bcachefs", PARTITION_TYPE_BCACHEFS, "bcachefs" },
		{ "xfs",      PARTITION_TYPE_XFS,      "xfs" },
		{ "jfs",      PARTITION_TYPE_JFS,      "jfs" },
		{ "zfs",      PARTITION_TYPE_ZFS,      "zfs" },
		{ "zfs_member", PARTITION_TYPE_ZFS,    "zfs" },
		{ "vfat",     PARTITION_TYPE_VFAT,     "vfat" },
		{ "fat32",    PARTITION_TYPE_VFAT,     "vfat" },
		{ "exfat",    PARTITION_TYPE_EXFAT,    "exfat" },
		{ "ntfs",     PARTITION_TYPE_NTFS,     "ntfs" },
		{ "ntfs-3g",  PARTITION_TYPE_NTFS,     "ntfs" },
		{ "ntfs3",    PARTITION_TYPE_NTFS,     "ntfs" },
		{ "swap",     PARTITION_TYPE_SWAP,     "swap" },
		{ "empty",    PARTITION_TYPE_FREE,     "empty" },
		{ "none",     PARTITION_TYPE_NONE,     "none" },
	};
	GstDisksPartition *part;
	gchar *name;
	gsize i;

	for (i = 0; i < G_N_ELEMENTS (cases); i++) {
		GstPartitionTypeFs got = gst_disks_partition_get_typefs_from_name (cases[i].name);
		gchar *canon = gst_disks_partition_get_typefs (got);
		gchar *hr = gst_disks_partition_get_human_readable_typefs (got);

		g_assert_cmpint (got, ==, cases[i].expected);
		g_assert_cmpstr (canon, ==, cases[i].canonical);
		g_assert_nonnull (hr);
		g_assert_cmpint (gst_disks_partition_get_typefs_from_hr_name (hr), ==, got);

		g_free (canon);
		g_free (hr);
	}

	g_assert_cmpint (gst_disks_partition_get_typefs_from_name (NULL), ==, PARTITION_TYPE_UNKNOWN);
	g_assert_cmpint (gst_disks_partition_get_typefs_from_name ("bogusfs"), ==, PARTITION_TYPE_UNKNOWN);
	g_assert_cmpint (gst_disks_partition_get_typefs_from_hr_name (NULL), ==, PARTITION_TYPE_UNKNOWN);

	part = gst_disks_partition_new ();
	g_object_set (part, "device", "/dev/nvme0n1p2", NULL);
	g_object_get (part, "name", &name, NULL);
	g_assert_cmpstr (name, ==, "Partition 2");
	g_free (name);

	g_object_set (part, "device", "/dev/sda1", NULL);
	g_object_get (part, "name", &name, NULL);
	g_assert_cmpstr (name, ==, "Partition 1");
	g_free (name);

	g_object_set (part, "device", "/dev/mmcblk0p12", NULL);
	g_object_get (part, "name", &name, NULL);
	g_assert_cmpstr (name, ==, "Partition 12");
	g_free (name);

	g_object_set (part, "device", "", NULL);
	g_object_get (part, "name", &name, NULL);
	g_assert_cmpstr (name, ==, "Unknown");
	g_free (name);

	g_object_unref (part);

	return 0;
}
