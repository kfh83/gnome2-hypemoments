/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */

/* nautilus-freedesktop-dbus.c - org.freedesktop.FileManager1 D-Bus service
 *
 * Implements ShowFolders, ShowItems, and ShowItemProperties so modern
 * applications (Firefox, Chromium, GTK 3/4, Qt, xdg-desktop-portal) can open
 * folders, highlight specific files, and inspect properties in Nautilus 2.10.
 */

#include <config.h>

#include "nautilus-freedesktop-dbus.h"

#include <string.h>
#include <gio/gio.h>
#include <libgnomevfs/gnome-vfs-uri.h>
#include <libgnomevfs/gnome-vfs-utils.h>
#include <eel/eel-preferences.h>
#include <eel/eel-glib-extensions.h>
#include <libnautilus-private/nautilus-file.h>
#include <libnautilus-private/nautilus-global-preferences.h>

#include "nautilus-window.h"
#include "file-manager/fm-properties-window.h"

#define FDO_DBUS_NAME  "org.freedesktop.FileManager1"
#define FDO_DBUS_PATH  "/org/freedesktop/FileManager1"
#define FDO_DBUS_IFACE "org.freedesktop.FileManager1"

static const char introspection_xml[] =
	"<node>"
	"  <interface name='org.freedesktop.FileManager1'>"
	"    <method name='ShowFolders'>"
	"      <arg type='as' name='URIs' direction='in'/>"
	"      <arg type='s' name='StartupId' direction='in'/>"
	"    </method>"
	"    <method name='ShowItems'>"
	"      <arg type='as' name='URIs' direction='in'/>"
	"      <arg type='s' name='StartupId' direction='in'/>"
	"    </method>"
	"    <method name='ShowItemProperties'>"
	"      <arg type='as' name='URIs' direction='in'/>"
	"      <arg type='s' name='StartupId' direction='in'/>"
	"    </method>"
	"  </interface>"
	"</node>";

static guint fdo_owner_id = 0;
static guint fdo_registration_id = 0;
static GDBusConnection *fdo_connection = NULL;
static GDBusNodeInfo *fdo_introspection = NULL;

static char *
normalize_uri (const char *raw_uri)
{
	char *uri;
	gsize len;

	if (raw_uri == NULL || raw_uri[0] == '\0') {
		return NULL;
	}

	if (g_path_is_absolute (raw_uri)) {
		uri = gnome_vfs_get_uri_from_local_path (raw_uri);
	} else {
		uri = g_strdup (raw_uri);
	}

	if (uri == NULL) {
		return NULL;
	}

	/* Strip trailing slashes except for scheme root (e.g. file:///) so
	 * gnome_vfs_uri_get_parent() resolves the enclosing directory. */
	len = strlen (uri);
	while (len > 1 && uri[len - 1] == '/') {
		if (len >= 3 && uri[len - 2] == '/' && uri[len - 3] == '/') {
			break;
		}
		if (len >= 4 && uri[len - 2] == '/' && uri[len - 3] == ':') {
			break;
		}
		uri[--len] = '\0';
	}

	return uri;
}

static void
open_location_with_selection (NautilusApplication *application,
			      const char          *location_uri,
			      GList               *selection,
			      const char          *startup_id)
{
	NautilusWindow *window;
	const char *sid = (startup_id != NULL && startup_id[0] != '\0') ? startup_id : NULL;

	if (eel_preferences_get_boolean (NAUTILUS_PREFERENCES_ALWAYS_USE_BROWSER)) {
		window = nautilus_application_create_navigation_window (application,
									sid,
									gdk_screen_get_default ());
		if (selection != NULL) {
			nautilus_window_go_to_with_selection (window, location_uri, selection);
		} else {
			nautilus_window_go_to (window, location_uri);
		}
	} else {
		nautilus_application_present_spatial_window_with_selection (application,
									    NULL,
									    sid,
									    location_uri,
									    selection,
									    gdk_screen_get_default ());
	}
}

static void
handle_show_folders (NautilusApplication *application,
		     const char * const  *uris,
		     const char          *startup_id)
{
	int i;

	for (i = 0; uris != NULL && uris[i] != NULL; i++) {
		char *uri = normalize_uri (uris[i]);
		if (uri == NULL) {
			continue;
		}
		open_location_with_selection (application, uri, NULL, startup_id);
		g_free (uri);
	}
}

typedef struct {
	char  *parent_uri;
	GList *selection;
} ParentGroup;

static void
parent_group_free (ParentGroup *group)
{
	g_free (group->parent_uri);
	eel_g_list_free_deep (group->selection);
	g_free (group);
}

static void
handle_show_items (NautilusApplication *application,
		   const char * const  *uris,
		   const char          *startup_id)
{
	GHashTable *by_parent;
	GList *groups = NULL;
	GList *l;
	int i;

	by_parent = g_hash_table_new (g_str_hash, g_str_equal);

	for (i = 0; uris != NULL && uris[i] != NULL; i++) {
		char *item_uri;
		GnomeVFSURI *vfs_uri;
		GnomeVFSURI *parent_vfs_uri;
		char *parent_uri;
		ParentGroup *group;

		item_uri = normalize_uri (uris[i]);
		if (item_uri == NULL) {
			continue;
		}

		vfs_uri = gnome_vfs_uri_new (item_uri);
		parent_vfs_uri = (vfs_uri != NULL) ? gnome_vfs_uri_get_parent (vfs_uri) : NULL;
		if (vfs_uri != NULL) {
			gnome_vfs_uri_unref (vfs_uri);
		}

		if (parent_vfs_uri == NULL) {
			/* Root URI or unparseable parent: open directly without selection. */
			open_location_with_selection (application, item_uri, NULL, startup_id);
			g_free (item_uri);
			continue;
		}

		parent_uri = gnome_vfs_uri_to_string (parent_vfs_uri, GNOME_VFS_URI_HIDE_NONE);
		gnome_vfs_uri_unref (parent_vfs_uri);

		group = g_hash_table_lookup (by_parent, parent_uri);
		if (group == NULL) {
			group = g_new0 (ParentGroup, 1);
			group->parent_uri = parent_uri;
			g_hash_table_insert (by_parent, group->parent_uri, group);
			groups = g_list_append (groups, group);
		} else {
			g_free (parent_uri);
		}

		group->selection = g_list_append (group->selection, item_uri);
	}

	for (l = groups; l != NULL; l = l->next) {
		ParentGroup *group = l->data;
		open_location_with_selection (application,
					      group->parent_uri,
					      group->selection,
					      startup_id);
		parent_group_free (group);
	}

	g_list_free (groups);
	g_hash_table_destroy (by_parent);
}

static void
handle_show_item_properties (const char * const *uris)
{
	GList *files = NULL;
	int i;

	for (i = 0; uris != NULL && uris[i] != NULL; i++) {
		char *uri = normalize_uri (uris[i]);
		NautilusFile *file;

		if (uri == NULL) {
			continue;
		}

		file = nautilus_file_get (uri);
		g_free (uri);

		if (file != NULL) {
			files = g_list_append (files, file);
		}
	}

	if (files != NULL) {
		fm_properties_window_present (files, NULL);
		nautilus_file_list_free (files);
	}
}

static void
on_method_call (GDBusConnection       *connection,
		const char            *sender,
		const char            *object_path,
		const char            *interface_name,
		const char            *method_name,
		GVariant              *parameters,
		GDBusMethodInvocation *invocation,
		gpointer               user_data)
{
	NautilusApplication *application = NAUTILUS_APPLICATION (user_data);
	const char **uris = NULL;
	const char *startup_id = NULL;

	if (g_strcmp0 (method_name, "ShowFolders") == 0) {
		g_variant_get (parameters, "(^a&s&s)", &uris, &startup_id);
		handle_show_folders (application, uris, startup_id);
		g_free (uris);
		g_dbus_method_invocation_return_value (invocation, NULL);
	} else if (g_strcmp0 (method_name, "ShowItems") == 0) {
		g_variant_get (parameters, "(^a&s&s)", &uris, &startup_id);
		handle_show_items (application, uris, startup_id);
		g_free (uris);
		g_dbus_method_invocation_return_value (invocation, NULL);
	} else if (g_strcmp0 (method_name, "ShowItemProperties") == 0) {
		g_variant_get (parameters, "(^a&s&s)", &uris, &startup_id);
		handle_show_item_properties (uris);
		g_free (uris);
		g_dbus_method_invocation_return_value (invocation, NULL);
	} else {
		g_dbus_method_invocation_return_error (invocation,
						       G_DBUS_ERROR,
						       G_DBUS_ERROR_UNKNOWN_METHOD,
						       "Unknown method %s", method_name);
	}
}

static const GDBusInterfaceVTable interface_vtable = {
	on_method_call,
	NULL,
	NULL,
	{ 0 }
};

static void
on_bus_acquired (GDBusConnection *connection,
		 const char      *name,
		 gpointer         user_data)
{
	GError *error = NULL;

	fdo_connection = g_object_ref (connection);
	fdo_registration_id = g_dbus_connection_register_object (
		connection,
		FDO_DBUS_PATH,
		fdo_introspection->interfaces[0],
		&interface_vtable,
		user_data,
		NULL,
		&error);

	if (fdo_registration_id == 0) {
		g_warning ("Failed to register %s: %s",
			   FDO_DBUS_IFACE,
			   error ? error->message : "unknown error");
		g_clear_error (&error);
	}
}

void
nautilus_freedesktop_dbus_register (NautilusApplication *application)
{
	GError *error = NULL;

	g_return_if_fail (NAUTILUS_IS_APPLICATION (application));

	if (fdo_owner_id != 0) {
		return;
	}

	fdo_introspection = g_dbus_node_info_new_for_xml (introspection_xml, &error);
	if (fdo_introspection == NULL) {
		g_warning ("Failed to parse FileManager1 introspection XML: %s",
			   error ? error->message : "unknown error");
		g_clear_error (&error);
		return;
	}

	fdo_owner_id = g_bus_own_name (G_BUS_TYPE_SESSION,
				       FDO_DBUS_NAME,
				       G_BUS_NAME_OWNER_FLAGS_NONE,
				       on_bus_acquired,
				       NULL,
				       NULL,
				       application,
				       NULL);
}

void
nautilus_freedesktop_dbus_unregister (void)
{
	if (fdo_registration_id != 0 && fdo_connection != NULL) {
		g_dbus_connection_unregister_object (fdo_connection, fdo_registration_id);
		fdo_registration_id = 0;
	}

	g_clear_object (&fdo_connection);

	if (fdo_owner_id != 0) {
		g_bus_unown_name (fdo_owner_id);
		fdo_owner_id = 0;
	}

	if (fdo_introspection != NULL) {
		g_dbus_node_info_unref (fdo_introspection);
		fdo_introspection = NULL;
	}
}
