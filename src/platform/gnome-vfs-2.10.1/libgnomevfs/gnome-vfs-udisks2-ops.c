/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/* gnome-vfs-udisks2-ops.c - mounting through UDisks2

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

#include "gnome-vfs-udisks2-ops.h"

#include <gio/gio.h>

#define UDISKS2_NAME       "org.freedesktop.UDisks2"
#define UDISKS2_BLOCK      UDISKS2_NAME ".Block"
#define UDISKS2_DRIVE      UDISKS2_NAME ".Drive"
#define UDISKS2_FILESYSTEM UDISKS2_NAME ".Filesystem"

static GVariant *
call (const char *object, const char *interface, const char *method,
      GVariant *parameters, const char *reply_type, GError **error)
{
	GDBusConnection *connection;
	GVariant *reply;

	connection = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, error);
	if (connection == NULL) {
		g_variant_unref (g_variant_ref_sink (parameters));
		return NULL;
	}

	/* A password dialog may be open for any time. */
	reply = g_dbus_connection_call_sync (connection, UDISKS2_NAME, object, interface, method,
					     parameters, G_VARIANT_TYPE (reply_type),
					     G_DBUS_CALL_FLAGS_ALLOW_INTERACTIVE_AUTHORIZATION,
					     G_MAXINT, NULL, error);
	g_object_unref (connection);
	if (reply == NULL && error != NULL)
		g_dbus_error_strip_remote_error (*error);
	return reply;
}

static gboolean
call_simple (const char *object, const char *interface, const char *method,
	     const char *reply_type, GError **error)
{
	GVariant *reply = call (object, interface, method, g_variant_new ("(a{sv})", NULL), reply_type, error);

	if (reply == NULL)
		return FALSE;
	g_variant_unref (reply);
	return TRUE;
}

gboolean
_gnome_vfs_udisks2_mount (const char *block, GError **error)
{
	return call_simple (block, UDISKS2_FILESYSTEM, "Mount", "(s)", error);
}

gboolean
_gnome_vfs_udisks2_unmount (const char *block, GError **error)
{
	return call_simple (block, UDISKS2_FILESYSTEM, "Unmount", "()", error);
}

static GVariant *
get_property (GVariant *objects, const char *object, const char *interface,
	      const char *property, const char *type)
{
	GVariant *interfaces, *properties = NULL, *value = NULL;

	interfaces = g_variant_lookup_value (objects, object, G_VARIANT_TYPE ("a{sa{sv}}"));
	if (interfaces != NULL) {
		properties = g_variant_lookup_value (interfaces, interface, G_VARIANT_TYPE_VARDICT);
		g_variant_unref (interfaces);
	}
	if (properties != NULL) {
		value = g_variant_lookup_value (properties, property, G_VARIANT_TYPE (type));
		g_variant_unref (properties);
	}
	return value;
}

gboolean
_gnome_vfs_udisks2_eject (const char *block, GError **error)
{
	GVariant *reply, *objects, *drive, *other_drive, *paths, *ejectable;
	GVariantIter iter;
	const char *path;
	gboolean success = TRUE;

	reply = call ("/org/freedesktop/UDisks2", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects",
		      g_variant_new ("()"), "(a{oa{sa{sv}}})", error);
	if (reply == NULL)
		return FALSE;
	objects = g_variant_get_child_value (reply, 0);
	g_variant_unref (reply);

	drive = get_property (objects, block, UDISKS2_BLOCK, "Drive", "o");
	if (drive == NULL) {
		g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_OBJECT, "%s", block);
		g_variant_unref (objects);
		return FALSE;
	}

	g_variant_iter_init (&iter, objects);
	while (success && g_variant_iter_next (&iter, "{&o@a{sa{sv}}}", &path, NULL)) {
		other_drive = get_property (objects, path, UDISKS2_BLOCK, "Drive", "o");
		paths = get_property (objects, path, UDISKS2_FILESYSTEM, "MountPoints", "aay");
		if (other_drive != NULL && paths != NULL &&
		    g_variant_equal (other_drive, drive) && g_variant_n_children (paths) > 0)
			success = _gnome_vfs_udisks2_unmount (path, error);
		g_clear_pointer (&other_drive, g_variant_unref);
		g_clear_pointer (&paths, g_variant_unref);
	}

	/* A drive that can't let go of its medium is done once it is unmounted. */
	path = g_variant_get_string (drive, NULL);
	ejectable = get_property (objects, path, UDISKS2_DRIVE, "Ejectable", "b");
	if (success && ejectable != NULL && g_variant_get_boolean (ejectable))
		success = call_simple (path, UDISKS2_DRIVE, "Eject", "()", error);

	g_clear_pointer (&ejectable, g_variant_unref);
	g_variant_unref (drive);
	g_variant_unref (objects);
	return success;
}
