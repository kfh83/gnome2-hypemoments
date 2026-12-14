/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring-service.c - talking to the password service

   The Gnome Keyring Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Library General Public License as
   published by the Free Software Foundation; either version 2 of the
   License, or (at your option) any later version.

   The Gnome Keyring Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Library General Public License for more details.

   You should have received a copy of the GNU Library General Public
   License along with the Gnome Library; see the file COPYING.LIB.  If not,
   write to the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.
*/

#include <string.h>

#include "gnome-keyring-service.h"

#define SERVICE_NAME "org.freedesktop.secrets"
#define COLLECTION_PREFIX SERVICE_PATH "/collection/"

SecretService *
keyring_service_open (SecretServiceFlags flags, GCancellable *cancellable, GnomeKeyringResult *result)
{
	SecretService *service;
	GError *error = NULL;

	service = secret_service_open_sync (SECRET_TYPE_SERVICE, NULL, flags, cancellable, &error);
	if (service != NULL)
		*result = GNOME_KEYRING_RESULT_OK;
	else if (keyring_result_from_error (error) == GNOME_KEYRING_RESULT_CANCELLED)
		*result = GNOME_KEYRING_RESULT_CANCELLED;
	else
		*result = GNOME_KEYRING_RESULT_NO_KEYRING_DAEMON;
	return service;
}

void
keyring_service_close (SecretService *service)
{
	const char *session = secret_service_get_session_dbus_path (service);

	/* The service would keep the session until the program leaves the bus. */
	if (session != NULL)
		g_dbus_connection_call (g_dbus_proxy_get_connection (G_DBUS_PROXY (service)), SERVICE_NAME, session,
					"org.freedesktop.Secret.Session", "Close", NULL, NULL,
					G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL);
	g_object_unref (service);
}

GnomeKeyringResult
keyring_result_from_error (GError *error)
{
	GnomeKeyringResult result = GNOME_KEYRING_RESULT_IO_ERROR;
	char *remote = g_dbus_error_get_remote_error (error);

	if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
		result = GNOME_KEYRING_RESULT_CANCELLED;
	else if (g_error_matches (error, SECRET_ERROR, SECRET_ERROR_IS_LOCKED) ||
		 g_strcmp0 (remote, "org.freedesktop.Secret.Error.IsLocked") == 0 ||
		 g_strcmp0 (remote, "org.gnome.keyring.Error.Denied") == 0)
		result = GNOME_KEYRING_RESULT_DENIED;
	else if (g_error_matches (error, SECRET_ERROR, SECRET_ERROR_NO_SUCH_OBJECT) ||
		 g_strcmp0 (remote, "org.freedesktop.Secret.Error.NoSuchObject") == 0)
		result = GNOME_KEYRING_RESULT_NO_SUCH_KEYRING;
	else if (g_error_matches (error, G_DBUS_ERROR, G_DBUS_ERROR_SERVICE_UNKNOWN) ||
		 g_error_matches (error, G_DBUS_ERROR, G_DBUS_ERROR_NAME_HAS_NO_OWNER) ||
		 g_error_matches (error, G_DBUS_ERROR, G_DBUS_ERROR_NO_SERVER) ||
		 (error->domain == G_DBUS_ERROR &&
		  error->code >= G_DBUS_ERROR_SPAWN_EXEC_FAILED && error->code <= G_DBUS_ERROR_SPAWN_NO_MEMORY))
		result = GNOME_KEYRING_RESULT_NO_KEYRING_DAEMON;

	g_free (remote);
	g_error_free (error);
	return result;
}

GVariant *
keyring_service_call (SecretService *service, const char *path, const char *interface, const char *method,
		      GVariant *args, GCancellable *cancellable, GError **error)
{
	return g_dbus_connection_call_sync (g_dbus_proxy_get_connection (G_DBUS_PROXY (service)), SERVICE_NAME, path,
					    interface, method, args, NULL, G_DBUS_CALL_FLAGS_NONE, -1, cancellable, error);
}

GVariant *
keyring_service_get_properties (SecretService *service, const char *path, const char *interface,
				GCancellable *cancellable, GError **error)
{
	GVariant *reply, *properties;

	reply = keyring_service_call (service, path, "org.freedesktop.DBus.Properties", "GetAll",
				      g_variant_new ("(s)", interface), cancellable, error);
	if (reply == NULL)
		return NULL;
	properties = g_variant_get_child_value (reply, 0);
	g_variant_unref (reply);
	return properties;
}

gboolean
keyring_service_set_property (SecretService *service, const char *path, const char *interface,
			      const char *property, GVariant *value, GCancellable *cancellable, GError **error)
{
	GVariant *reply;

	reply = keyring_service_call (service, path, "org.freedesktop.DBus.Properties", "Set",
				      g_variant_new ("(ssv)", interface, property, value), cancellable, error);
	if (reply == NULL)
		return FALSE;
	g_variant_unref (reply);
	return TRUE;
}

char *
keyring_name_from_path (const char *path)
{
	GString *name;
	const char *p;

	if (!g_str_has_prefix (path, COLLECTION_PREFIX))
		return NULL;

	/* A path can only hold letters, digits and underscores. Other bytes are an underscore and two hex digits. */
	name = g_string_new (NULL);
	for (p = path + strlen (COLLECTION_PREFIX); *p != '\0' && *p != '/'; p++) {
		if (p[0] == '_' && g_ascii_isxdigit (p[1]) && g_ascii_isxdigit (p[2])) {
			g_string_append_c (name, (char) (g_ascii_xdigit_value (p[1]) << 4 | g_ascii_xdigit_value (p[2])));
			p += 2;
		} else {
			g_string_append_c (name, *p);
		}
	}
	if (!g_utf8_validate (name->str, (gssize) name->len, NULL)) {
		g_string_free (name, TRUE);
		return NULL;
	}
	return g_string_free (name, FALSE);
}

guint32
keyring_id_from_path (const char *path)
{
	const char *slash = strrchr (path, '/');
	guint64 id;

	if (slash == NULL || !g_ascii_string_to_unsigned (slash + 1, 10, 1, G_MAXUINT32, &id, NULL))
		return 0;
	return (guint32) id;
}

static GnomeKeyringResult
find_default_path (SecretService *service, GCancellable *cancellable, char **path)
{
	GVariant *reply;
	GError *error = NULL;

	reply = keyring_service_call (service, SERVICE_PATH, SERVICE_INTERFACE, "ReadAlias",
				      g_variant_new ("(s)", "default"), cancellable, &error);
	if (reply == NULL)
		return keyring_result_from_error (error);
	g_variant_get (reply, "(o)", path);
	g_variant_unref (reply);
	if (strcmp (*path, "/") != 0)
		return GNOME_KEYRING_RESULT_OK;
	g_clear_pointer (path, g_free);
	return GNOME_KEYRING_RESULT_NO_SUCH_KEYRING;
}

GnomeKeyringResult
keyring_find_path (SecretService *service, const char *name, GCancellable *cancellable, char **path)
{
	GVariant *properties, *collection;
	GVariantIter *paths = NULL;
	GError *error = NULL;
	const char *candidate, *label;
	char *candidate_name;

	*path = NULL;
	if (name == NULL)
		return find_default_path (service, cancellable, path);

	properties = keyring_service_get_properties (service, SERVICE_PATH, SERVICE_INTERFACE, cancellable, &error);
	if (properties == NULL)
		return keyring_result_from_error (error);

	if (g_variant_lookup (properties, "Collections", "ao", &paths)) {
		while (*path == NULL && g_variant_iter_next (paths, "&o", &candidate)) {
			candidate_name = keyring_name_from_path (candidate);
			if (g_strcmp0 (candidate_name, name) == 0)
				*path = g_strdup (candidate);
			g_free (candidate_name);
		}
		g_variant_iter_free (paths);
	}

	/* The service changes some characters of the name that a keyring is created with, and keeps that name as the label. */
	if (*path == NULL && g_variant_lookup (properties, "Collections", "ao", &paths)) {
		while (*path == NULL && g_variant_iter_next (paths, "&o", &candidate)) {
			collection = keyring_service_get_properties (service, candidate, COLLECTION_INTERFACE, cancellable, NULL);
			if (collection == NULL)
				continue;
			if (g_variant_lookup (collection, "Label", "&s", &label) && strcmp (label, name) == 0)
				*path = g_strdup (candidate);
			g_variant_unref (collection);
		}
		g_variant_iter_free (paths);
	}
	g_variant_unref (properties);

	if (*path == NULL)
		return g_cancellable_is_cancelled (cancellable) ? GNOME_KEYRING_RESULT_CANCELLED : GNOME_KEYRING_RESULT_NO_SUCH_KEYRING;
	return GNOME_KEYRING_RESULT_OK;
}

GnomeKeyringResult
keyring_unlock_path (SecretService *service, const char *path, GCancellable *cancellable)
{
	const char *paths[] = { path, NULL };
	GError *error = NULL;
	char **unlocked = NULL;
	gint n_unlocked;

	n_unlocked = secret_service_unlock_dbus_paths_sync (service, paths, cancellable, &unlocked, &error);
	g_strfreev (unlocked);
	if (error != NULL)
		return keyring_result_from_error (error);
	return n_unlocked > 0 ? GNOME_KEYRING_RESULT_OK : GNOME_KEYRING_RESULT_DENIED;
}

GnomeKeyringResult
keyring_create_with_prompt (SecretService *service, const char *name, const char *alias, GCancellable *cancellable, char **path)
{
	GHashTable *properties;
	GError *error = NULL;

	properties = g_hash_table_new_full (g_str_hash, g_str_equal, NULL, (GDestroyNotify) G_CALLBACK (g_variant_unref));
	g_hash_table_insert (properties, COLLECTION_INTERFACE ".Label", g_variant_ref_sink (g_variant_new_string (name)));
	*path = secret_service_create_collection_dbus_path_sync (service, properties, alias, SECRET_COLLECTION_CREATE_NONE,
								 cancellable, &error);
	g_hash_table_unref (properties);
	if (*path != NULL)
		return GNOME_KEYRING_RESULT_OK;
	/* There is no error when the user dismissed the prompt. */
	return error != NULL ? keyring_result_from_error (error) : GNOME_KEYRING_RESULT_DENIED;
}

GnomeKeyringResult
keyring_delete_object (SecretService *service, const char *path, const char *interface, GCancellable *cancellable)
{
	GVariant *reply, *answer;
	GError *error = NULL;
	const char *prompt;
	GnomeKeyringResult result = GNOME_KEYRING_RESULT_OK;

	reply = keyring_service_call (service, path, interface, "Delete", NULL, cancellable, &error);
	if (reply == NULL)
		return keyring_result_from_error (error);

	g_variant_get (reply, "(&o)", &prompt);
	if (strcmp (prompt, "/") != 0) {
		answer = secret_service_prompt_at_dbus_path_sync (service, prompt, cancellable, NULL, &error);
		if (answer != NULL)
			g_variant_unref (answer);
		else
			result = error != NULL ? keyring_result_from_error (error) : GNOME_KEYRING_RESULT_DENIED;
	}
	g_variant_unref (reply);
	return result;
}
