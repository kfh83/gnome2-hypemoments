/* Verify modern filesystems support Trash and read-only/pseudo ones do not. */
#include <glib.h>
#include "gnome-vfs-filesystem-type.h"

int
main (void)
{
	static const char *const trash_fs[] = {
		"ext2", "ext3", "ext4", "ext4dev", "btrfs", "f2fs", "bcachefs",
		"xfs", "jfs", "zfs", "reiserfs", "reiser4",
		"vfat", "exfat", "ntfs-3g", "ntfs3", "fuseblk",
		"cifs", "nfs", "nfs4", "tmpfs", "overlay", "hfsplus",
		"apfs", "virtiofs", "9p", "sshfs", "fuse.sshfs",
	};
	static const char *const no_trash_fs[] = {
		"iso9660", "cd9660", "proc", "procfs", "devfs", "udf",
		"squashfs", "erofs", "sysfs", "devtmpfs", "cgroup2", "efivarfs",
		"unknown-fs",
	};
	gsize i;

	for (i = 0; i < G_N_ELEMENTS (trash_fs); i++) {
		char *name = _gnome_vfs_filesystem_volume_name (trash_fs[i]);
		g_assert_true (_gnome_vfs_filesystem_use_trash (trash_fs[i]));
		g_assert_nonnull (name);
		g_assert_cmpstr (name, !=, "Unknown");
		g_free (name);
	}

	for (i = 0; i < G_N_ELEMENTS (no_trash_fs); i++)
		g_assert_false (_gnome_vfs_filesystem_use_trash (no_trash_fs[i]));

	return 0;
}
