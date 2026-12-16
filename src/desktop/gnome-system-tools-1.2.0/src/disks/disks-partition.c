/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*  
 * Copyright (C) 2001 Ximian, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307, USA.
 *
 * Authors: Alvaro Peña Gonzalez <apg@esware.com>
 *          Carlos Garcia Campos <elkalmail@yahoo.es>
 */

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <string.h>
#include <glib/gi18n.h>

#include "disks-mountable.h"
#include "disks-partition.h"
#include "disks-gui.h"
#include "transfer.h"

#define PARENT_TYPE G_TYPE_OBJECT

enum {
	PROP_0,
	PROP_NAME,
	PROP_DEVICE,
	PROP_TYPE,
	PROP_POINT,
	PROP_SIZE,
	PROP_FREE,
	PROP_BOOTABLE,
	PROP_INTEGRITYCHECK,
	PROP_MOUNTED,
	PROP_LISTED,
	PROP_DETECTED,
	PROP_DISK
};

struct _GstDisksPartitionPriv
{
	gchar    *name;
	gchar    *device;
	GstPartitionTypeFs type;
	gchar    *point;
	gulong    size;
	gulong    free;
	gboolean  bootable;
	gboolean  integritycheck;
	gboolean  mounted;
	gboolean  listed;
	gboolean  detected;
	gpointer  disk;
};

static GstPartitionTypeFsInfo partition_type_fs_info[] = {
	{ "ext2",     "Extended 2",                 "mkfs.ext2" },
	{ "ext3",     "Extended 3",                 "mkfs.ext3" },
	{ "ext4",     "Extended 4",                 "mkfs.ext4" },
	{ "btrfs",    "Btrfs",                      "mkfs.btrfs" },
	{ "f2fs",     "F2FS",                       "mkfs.f2fs" },
	{ "bcachefs", "Bcachefs",                   "mkfs.bcachefs" },
	{ "reiserfs", "ReiserFS",                   "mkfs.reiserfs" },
	{ "xfs",      "XFS",                        "mkfs.xfs" },
	{ "jfs",      "JFS",                        "mkfs.jfs" },
	{ "zfs",      "ZFS",                        NULL },
	{ "vfat",     "Windows Virtual FAT (vfat)", "mkfs.vfat" },
	{ "exfat",    "ExFAT",                      "mkfs.exfat" },
	{ "ntfs",     "Windows NTFS",               "mkfs.ntfs" },
	{ "swap",     "Memory Swap",                "mkswap" },
	{ "empty",    "Free Space",                 NULL },
	{ "auto",     "Unknown",                    NULL },
	{ "none",     "Unformatted",                NULL },
};

static void partition_init       (GTypeInstance *instance, gpointer g_class);
static void partition_class_init (gpointer       g_class,  gpointer class_data);
static void partition_finalize   (GObject                       *object);

static void partition_set_property (GObject  *object, guint prop_id,
				    const GValue *value, GParamSpec *spec);
static void partition_get_property (GObject  *object, guint prop_id,
				    GValue *value, GParamSpec *spec);

static void partition_mount          (GstDisksMountable *mountable);
static void partition_mountable_init (gpointer g_iface, gpointer iface_data);

static GObjectClass *parent_class = NULL;

#define GST_PARTITION_TYPE (gst_partition_typefs_get_type ())

static GType
gst_partition_typefs_get_type (void)
{
	static gsize partition_typefs_type = 0;
	static const GEnumValue partition_typefs[] = {
		{ PARTITION_TYPE_EXT2,     "0", NULL },
		{ PARTITION_TYPE_EXT3,     "1", NULL },
		{ PARTITION_TYPE_EXT4,     "2", NULL },
		{ PARTITION_TYPE_BTRFS,    "3", NULL },
		{ PARTITION_TYPE_F2FS,     "4", NULL },
		{ PARTITION_TYPE_BCACHEFS, "5", NULL },
		{ PARTITION_TYPE_REISERFS, "6", NULL },
		{ PARTITION_TYPE_XFS,      "7", NULL },
		{ PARTITION_TYPE_JFS,      "8", NULL },
		{ PARTITION_TYPE_ZFS,      "9", NULL },
		{ PARTITION_TYPE_VFAT,     "10", NULL },
		{ PARTITION_TYPE_EXFAT,    "11", NULL },
		{ PARTITION_TYPE_NTFS,     "12", NULL },
		{ PARTITION_TYPE_SWAP,     "13", NULL },
		{ PARTITION_TYPE_FREE,     "14", NULL },
		{ PARTITION_TYPE_UNKNOWN,  "15", NULL },
		{ PARTITION_TYPE_NONE,     "16", NULL },
		{ 0, NULL, NULL }
	};
	if (g_once_init_enter (&partition_typefs_type)) {
		GType g_define_type_id = g_enum_register_static ("GstPartitionTypeFs", partition_typefs);
		g_once_init_leave (&partition_typefs_type, g_define_type_id);
	}
	return partition_typefs_type;
}


GType
gst_disks_partition_get_type (void)
{
	static gsize type = 0;

	if (g_once_init_enter (&type)) {
		static const GTypeInfo info = {
			sizeof (GstDisksPartitionClass),
			NULL,
			NULL,
			partition_class_init,
			NULL,
			NULL,
			sizeof (GstDisksPartition),
			0,
			partition_init,
			NULL
		};
		static const GInterfaceInfo mountable_info = {
			partition_mountable_init,
			NULL,
			NULL
		};
		GType g_define_type_id = g_type_register_static (PARENT_TYPE, "GstDisksPartition",
								 &info, 0);
		g_type_add_interface_static (g_define_type_id,
					     GST_TYPE_DISKS_MOUNTABLE,
					     &mountable_info);
		g_once_init_leave (&type, g_define_type_id);
	}
	return type;
}

static void
partition_mountable_init (gpointer g_iface, gpointer iface_data)
{
	GstDisksMountableIface *iface = g_iface;

	iface->mount = partition_mount;
}

static void
partition_init (GTypeInstance *instance, gpointer g_class)
{
	GstDisksPartition *part = GST_DISKS_PARTITION (instance);

	g_return_if_fail (GST_IS_DISKS_PARTITION (part));

	part->priv = g_new0 (GstDisksPartitionPriv, 1);
	part->priv->name = g_strdup (_("Unknown"));
	part->priv->size = 0;
	part->priv->disk = NULL;
}

static void
partition_class_init (gpointer g_class, gpointer class_data)
{
	GObjectClass *object_class = G_OBJECT_CLASS (g_class);

	parent_class = g_type_class_peek_parent (g_class);

	object_class->set_property = partition_set_property;
	object_class->get_property = partition_get_property;

	g_object_class_install_property (object_class, PROP_NAME,
					 g_param_spec_string ("name", NULL, NULL,
							      NULL, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_DEVICE,
					 g_param_spec_string ("device", NULL, NULL,
							      NULL, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_TYPE,
					 g_param_spec_enum ("type", NULL, NULL, 
							    GST_PARTITION_TYPE,
							    0,
							    G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_POINT,
					 g_param_spec_string ("point", NULL, NULL,
							      NULL, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_SIZE,
					 g_param_spec_ulong ("size", NULL, NULL,
							     0, G_MAXULONG, 0,
							     G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_FREE,
					 g_param_spec_ulong ("free", NULL, NULL,
							     0, G_MAXULONG, 0,
							     G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_BOOTABLE,
					 g_param_spec_boolean ("bootable", NULL, NULL, 
							      FALSE, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_INTEGRITYCHECK,
					 g_param_spec_boolean ("integritycheck", NULL, NULL, 
							      FALSE, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_MOUNTED,
					 g_param_spec_boolean ("mounted", NULL, NULL, 
							      FALSE, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_LISTED,
					 g_param_spec_boolean ("listed", NULL, NULL, 
							      FALSE, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_DETECTED,
					 g_param_spec_boolean ("detected", NULL, NULL, 
							      FALSE, G_PARAM_READWRITE));
	g_object_class_install_property (object_class, PROP_DISK,
					 g_param_spec_pointer ("disk", NULL, NULL,
							       G_PARAM_READWRITE));
	
	object_class->finalize = partition_finalize;
}

static void
partition_finalize (GObject *object)
{
	GstDisksPartition *part = GST_DISKS_PARTITION (object);
	g_return_if_fail (GST_IS_DISKS_PARTITION (part));

	if (part->priv) {
		if (part->priv->name) {
			g_free (part->priv->name);
			part->priv->name = NULL;
		}

		if (part->priv->device) {
			g_free (part->priv->device);
			part->priv->device = NULL;
		}

		if (part->priv->point) {
			g_free (part->priv->point);
			part->priv->point = NULL;
		}

		if (part->priv->disk) {
			g_object_unref (G_OBJECT (part->priv->disk));
			part->priv->disk = NULL;
		}
		
		g_free (part->priv);
		part->priv = NULL;
	}
	
	if (G_OBJECT_CLASS (parent_class)->finalize)
		(* G_OBJECT_CLASS (parent_class)->finalize) (object);
}

GstDisksPartition*
gst_disks_partition_new (void)
{
	GstDisksPartition *part;
	
	part = g_object_new (GST_TYPE_DISKS_PARTITION, NULL);

	return part;
}

static gchar *
get_partition_name (const gchar *device)
{
	const gchar *slash, *end, *p;

	if (!device || !*device)
		return g_strdup (_("Unknown"));

	slash = strrchr (device, '/');
	p = slash ? slash + 1 : device;
	end = p + strlen (p);
	while (end > p && g_ascii_isdigit (end[-1]))
		end--;

	if (*end != '\0')
		return g_strdup_printf (_("Partition %s"), end);
	else
		return g_strdup (_("Unknown"));
}
		

static void
partition_set_property (GObject  *object, guint prop_id, const GValue *value,
				GParamSpec *spec)
{
	GstDisksPartition *part;
	gchar *part_name;

	g_return_if_fail (GST_IS_DISKS_PARTITION (object));

	part = GST_DISKS_PARTITION (object);

	switch (prop_id) {
	case PROP_NAME:
		if (part->priv->name) g_free (part->priv->name);
		part->priv->name = g_value_dup_string (value);
		break;
	case PROP_DEVICE:
		if (part->priv->device) g_free (part->priv->device);
		part->priv->device = g_value_dup_string (value);
		part_name = get_partition_name (part->priv->device);
		g_object_set (G_OBJECT (part), "name", part_name, NULL);
		g_free (part_name);
		break;
	case PROP_TYPE:
		part->priv->type = g_value_get_enum (value);
		if (part->priv->type == PARTITION_TYPE_SWAP) {
			g_object_set (G_OBJECT (part), "name",
				      _("Swap Partition"),
				      NULL);
		}

		if (part->priv->type == PARTITION_TYPE_FREE) {
			g_object_set (G_OBJECT (part), "name",
				      _("Free Space"),
				      NULL);
		}
		break;
	case PROP_POINT:
		if (part->priv->point) g_free (part->priv->point);
		part->priv->point = g_value_dup_string (value);
		break;
	case PROP_SIZE:
		part->priv->size = g_value_get_ulong (value);
		break;
	case PROP_FREE:
		part->priv->free = g_value_get_ulong (value);
		break;
	case PROP_BOOTABLE:
		part->priv->bootable = g_value_get_boolean (value);
		break;
	case PROP_INTEGRITYCHECK:
		part->priv->integritycheck = g_value_get_boolean (value);
		break;
	case PROP_MOUNTED:
		part->priv->mounted = g_value_get_boolean (value);
		break;
	case PROP_LISTED:
		part->priv->listed = g_value_get_boolean (value);
		break;
	case PROP_DETECTED:
		part->priv->detected = g_value_get_boolean (value);
		break;
	case PROP_DISK:
		if (part->priv->disk) {
			g_object_unref (G_OBJECT (part->priv->disk));
			part->priv->disk = NULL;
		}

		part->priv->disk = g_value_get_pointer (value);
		g_object_ref (G_OBJECT (part->priv->disk));
		break;
	default:
		break;
	}
}

static void
partition_get_property (GObject  *object, guint prop_id, GValue *value,
				GParamSpec *spec)
{
	GstDisksPartition *part;

	g_return_if_fail (GST_IS_DISKS_PARTITION (object));

	part = GST_DISKS_PARTITION (object);

	switch (prop_id) {
	case PROP_NAME:
		g_value_set_string (value, part->priv->name);
		break;
	case PROP_DEVICE:
		g_value_set_string (value, part->priv->device);
		break;
	case PROP_TYPE:
		g_value_set_enum (value, part->priv->type);
		break;
	case PROP_POINT:
		g_value_set_string (value, part->priv->point);
		break;
	case PROP_SIZE:
		g_value_set_ulong (value, part->priv->size);
		break;
	case PROP_FREE:
		g_value_set_ulong (value, part->priv->free);
		break;
	case PROP_BOOTABLE:
		g_value_set_boolean (value, part->priv->bootable);
		break;
	case PROP_INTEGRITYCHECK:
		g_value_set_boolean (value, part->priv->integritycheck);
		break;
	case PROP_MOUNTED:
		g_value_set_boolean (value, part->priv->mounted);
		break;
	case PROP_LISTED:
		g_value_set_boolean (value, part->priv->listed);
		break;
	case PROP_DETECTED:
		g_value_set_boolean (value, part->priv->detected);
		break;
	case PROP_DISK:
		g_value_set_pointer (value, part->priv->disk);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, spec);
	}
}

void
gst_disks_partition_setup_properties_widget (GstDisksPartition *part)
{
	gst_disks_gui_setup_partition_properties (part);
}

static void
partition_mount (GstDisksMountable *mountable)
{
	g_return_if_fail (GST_IS_DISKS_PARTITION (mountable));

	gst_disks_mount_partition (GST_DISKS_PARTITION (mountable));
}

void
gst_disks_partition_format (GstDisksPartition *part, GstPartitionTypeFs fs_type, const gchar *point)
{
	g_return_if_fail (GST_IS_DISKS_PARTITION (part));
	
	if (gst_disks_format_partition (part, fs_type)) {
		g_object_set (G_OBJECT (part), "point", point, NULL);
	}
}

void
gst_disks_partition_browse (GstDisksPartition *part)
{
	gchar *point, *browser;
	gchar *command;
	
	g_return_if_fail (GST_IS_DISKS_PARTITION (part));

	g_object_get (G_OBJECT (part), "point", &point, NULL);
	
	if (point) {
		if ((browser = g_find_program_in_path ("nautilus"))) {
			command = g_strdup_printf ("%s %s", browser, point);
			g_spawn_command_line_async (command, NULL);
			g_free (browser);
			g_free (command);
		}
	}
}

gchar *
gst_disks_partition_get_human_readable_typefs (GstPartitionTypeFs type)
{
	if (type < PARTITION_TYPE_NUM)
		return (g_strdup (partition_type_fs_info[type].fs_hr_name));
	else
		return NULL;
}

GstPartitionTypeFs
gst_disks_partition_get_typefs_from_name (const gchar *name)
{
	if (!name)
		return PARTITION_TYPE_UNKNOWN;

	if (g_ascii_strcasecmp (name, "ext2") == 0)
		return PARTITION_TYPE_EXT2;
	else if (g_ascii_strcasecmp (name, "ext3") == 0)
		return PARTITION_TYPE_EXT3;
	else if ((g_ascii_strcasecmp (name, "ext4") == 0) ||
		 (g_ascii_strcasecmp (name, "ext4dev") == 0))
		return PARTITION_TYPE_EXT4;
	else if (g_ascii_strcasecmp (name, "btrfs") == 0)
		return PARTITION_TYPE_BTRFS;
	else if (g_ascii_strcasecmp (name, "f2fs") == 0)
		return PARTITION_TYPE_F2FS;
	else if (g_ascii_strcasecmp (name, "bcachefs") == 0)
		return PARTITION_TYPE_BCACHEFS;
	else if (g_ascii_strcasecmp (name, "reiserfs") == 0)
		return PARTITION_TYPE_REISERFS;
	else if (g_ascii_strcasecmp (name, "xfs") == 0)
		return PARTITION_TYPE_XFS;
	else if (g_ascii_strcasecmp (name, "jfs") == 0)
		return PARTITION_TYPE_JFS;
	else if ((g_ascii_strcasecmp (name, "zfs") == 0) ||
		 (g_ascii_strcasecmp (name, "zfs_member") == 0))
		return PARTITION_TYPE_ZFS;
	else if ((g_ascii_strcasecmp (name, "vfat") == 0) ||
		 (g_ascii_strcasecmp (name, "fat") == 0) ||
		 (g_ascii_strcasecmp (name, "fat16") == 0) ||
		 (g_ascii_strcasecmp (name, "fat32") == 0) ||
		 (g_ascii_strcasecmp (name, "msdos") == 0))
		return PARTITION_TYPE_VFAT;
	else if (g_ascii_strcasecmp (name, "exfat") == 0)
		return PARTITION_TYPE_EXFAT;
	else if ((g_ascii_strcasecmp (name, "ntfs") == 0) ||
		 (g_ascii_strcasecmp (name, "ntfs-3g") == 0) ||
		 (g_ascii_strcasecmp (name, "ntfs3") == 0))
		return PARTITION_TYPE_NTFS;
	else if (g_ascii_strcasecmp (name, "swap") == 0)
		return PARTITION_TYPE_SWAP;
	else if (g_ascii_strcasecmp (name, "empty") == 0)
		return PARTITION_TYPE_FREE;
	else if (g_ascii_strcasecmp (name, "none") == 0)
		return PARTITION_TYPE_NONE;
	else
		return PARTITION_TYPE_UNKNOWN;
}

GstPartitionTypeFs
gst_disks_partition_get_typefs_from_hr_name (const gchar *name)
{
	gsize i;

	if (!name)
		return PARTITION_TYPE_UNKNOWN;

	for (i = 0; i < G_N_ELEMENTS (partition_type_fs_info); i++) {
		if (g_ascii_strcasecmp (name, partition_type_fs_info[i].fs_hr_name) == 0)
			return (GstPartitionTypeFs) i;
	}

	return PARTITION_TYPE_UNKNOWN;
}

gchar *
gst_disks_partition_get_typefs (GstPartitionTypeFs type)
{
	if (type < PARTITION_TYPE_NUM)
		return (g_strdup (partition_type_fs_info[type].fs_name));
	else
		return NULL;
}

GstPartitionTypeFsInfo *
gst_disks_partition_get_type_fs_info_table ()
{
	return partition_type_fs_info;
}

		
