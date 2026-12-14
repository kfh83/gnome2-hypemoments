/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring.c - library to talk to the password service: the keyrings

   Copyright (C) 2003 Red Hat, Inc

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

   Author: Alexander Larsson <alexl@redhat.com>
*/

#include <gio/gio.h>

#include "gnome-keyring.h"
#include "gnome-keyring-operation.h"
#include "gnome-keyring-private.h"
#include "gnome-keyring-service.h"

gboolean
gnome_keyring_is_available (void)
{
	SecretService *service;
	GnomeKeyringResult result;

	service = keyring_service_open (SECRET_SERVICE_OPEN_SESSION, NULL, &result);
	if (service == NULL)
		return FALSE;
	keyring_service_close (service);
	return TRUE;
}

static GnomeKeyringResult
set_default_keyring (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	GVariant *answer;
	GError *error = NULL;
	char *path = NULL;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	if (request->keyring != NULL)
		result = keyring_find_path (service, request->keyring, cancellable, &path);
	if (result == GNOME_KEYRING_RESULT_OK) {
		answer = keyring_service_call (service, SERVICE_PATH, SERVICE_INTERFACE, "SetAlias",
					       g_variant_new ("(so)", "default", path != NULL ? path : "/"), cancellable, &error);
		if (answer != NULL)
			g_variant_unref (answer);
		else
			result = keyring_result_from_error (error);
	}

	g_free (path);
	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_set_default_keyring (const char                             *keyring,
				   GnomeKeyringOperationDoneCallback       callback,
				   gpointer                                data,
				   GDestroyNotify                          destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_start (set_default_keyring, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_set_default_keyring_sync (const char *keyring)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_run (set_default_keyring, &request, NULL);
}

static GnomeKeyringResult
get_default_keyring (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	char *path;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, NULL, cancellable, &path);
	if (result == GNOME_KEYRING_RESULT_OK) {
		reply->value = keyring_name_from_path (path);
		reply->free_value = g_free;
		g_free (path);
	} else if (result == GNOME_KEYRING_RESULT_NO_SUCH_KEYRING) {
		/* The name is NULL when there is no default keyring. */
		result = GNOME_KEYRING_RESULT_OK;
	}

	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_get_default_keyring (GnomeKeyringOperationGetStringCallback  callback,
				   gpointer                                data,
				   GDestroyNotify                          destroy_data)
{
	const KeyringRequest request = { 0 };

	return keyring_start (get_default_keyring, &request, keyring_deliver_string, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_get_default_keyring_sync (char **keyring)
{
	const KeyringRequest request = { 0 };
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (get_default_keyring, &request, &reply);
	*keyring = reply.value;
	return result;
}

static void
free_names (gpointer names)
{
	g_list_free_full (names, g_free);
}

static GnomeKeyringResult
get_collections (SecretService *service, GCancellable *cancellable, GVariant **paths)
{
	GVariant *properties;
	GError *error = NULL;

	properties = keyring_service_get_properties (service, SERVICE_PATH, SERVICE_INTERFACE, cancellable, &error);
	if (properties == NULL)
		return keyring_result_from_error (error);
	*paths = g_variant_lookup_value (properties, "Collections", G_VARIANT_TYPE_OBJECT_PATH_ARRAY);
	g_variant_unref (properties);
	return *paths != NULL ? GNOME_KEYRING_RESULT_OK : GNOME_KEYRING_RESULT_IO_ERROR;
}

static GnomeKeyringResult
list_keyring_names (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	GVariant *paths;
	GVariantIter iter;
	const char *path;
	char *name;
	GList *names = NULL;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	result = get_collections (service, cancellable, &paths);
	if (result == GNOME_KEYRING_RESULT_OK) {
		g_variant_iter_init (&iter, paths);
		while (g_variant_iter_next (&iter, "&o", &path)) {
			name = keyring_name_from_path (path);
			if (name != NULL)
				names = g_list_prepend (names, name);
		}
		reply->value = g_list_reverse (names);
		reply->free_value = free_names;
		g_variant_unref (paths);
	}

	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_list_keyring_names (GnomeKeyringOperationGetListCallback    callback,
				  gpointer                                data,
				  GDestroyNotify                          destroy_data)
{
	const KeyringRequest request = { 0 };

	return keyring_start (list_keyring_names, &request, keyring_deliver_list, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_list_keyring_names_sync (GList **keyrings)
{
	const KeyringRequest request = { 0 };
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (list_keyring_names, &request, &reply);
	*keyrings = reply.value;
	return result;
}

static GnomeKeyringResult
lock_paths (SecretService *service, const char **paths, GCancellable *cancellable)
{
	GError *error = NULL;
	char **locked = NULL;

	secret_service_lock_dbus_paths_sync (service, paths, cancellable, &locked, &error);
	g_strfreev (locked);
	return error != NULL ? keyring_result_from_error (error) : GNOME_KEYRING_RESULT_OK;
}

static GnomeKeyringResult
lock_all (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	GVariant *paths;
	const char **path_array;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	result = get_collections (service, cancellable, &paths);
	if (result == GNOME_KEYRING_RESULT_OK) {
		path_array = g_variant_get_objv (paths, NULL);
		if (path_array[0] != NULL)
			result = lock_paths (service, path_array, cancellable);
		g_free (path_array);
		g_variant_unref (paths);
	}

	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_lock_all (GnomeKeyringOperationDoneCallback       callback,
			gpointer                                data,
			GDestroyNotify                          destroy_data)
{
	const KeyringRequest request = { 0 };

	return keyring_start (lock_all, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_lock_all_sync (void)
{
	const KeyringRequest request = { 0 };

	return keyring_run (lock_all, &request, NULL);
}

static GVariant *
encode_password (SecretService *service, const char *password)
{
	SecretValue *value = secret_value_new (password, -1, "text/plain");
	GVariant *encoded = g_variant_ref_sink (secret_service_encode_dbus_secret (service, value));

	secret_value_unref (value);
	return encoded;
}

/* Only GNOME's service takes a password from a program. Frees the error when it returns TRUE. */
static gboolean
password_unsupported (GError **error)
{
	if (!g_error_matches (*error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_METHOD) &&
	    !g_error_matches (*error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_INTERFACE))
		return FALSE;
	g_clear_error (error);
	return TRUE;
}

static GnomeKeyringResult
create_keyring (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	char *path = NULL;
	gboolean with_prompt = request->secret == NULL;

	if (request->keyring == NULL)
		return GNOME_KEYRING_RESULT_BAD_ARGUMENTS;

	service = keyring_service_open (SECRET_SERVICE_OPEN_SESSION, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, request->keyring, cancellable, &path);
	g_clear_pointer (&path, g_free);
	if (result != GNOME_KEYRING_RESULT_NO_SUCH_KEYRING) {
		keyring_service_close (service);
		return result == GNOME_KEYRING_RESULT_OK ? GNOME_KEYRING_RESULT_ALREADY_EXISTS : result;
	}
	result = GNOME_KEYRING_RESULT_OK;

	if (!with_prompt) {
		GVariantBuilder builder;
		GVariant *password, *answer;
		GError *error = NULL;

		g_variant_builder_init (&builder, G_VARIANT_TYPE ("a{sv}"));
		g_variant_builder_add (&builder, "{sv}", COLLECTION_INTERFACE ".Label", g_variant_new_string (request->keyring));
		password = encode_password (service, request->secret);
		answer = keyring_service_call (service, SERVICE_PATH, PASSWORD_INTERFACE, "CreateWithMasterPassword",
					       g_variant_new ("(a{sv}@(oayays))", &builder, password), cancellable, &error);
		g_variant_unref (password);
		if (answer != NULL)
			g_variant_unref (answer);
		else if (password_unsupported (&error))
			with_prompt = TRUE;
		else
			result = keyring_result_from_error (error);
	}
	if (with_prompt)
		result = keyring_create_with_prompt (service, request->keyring, NULL, cancellable, &path);

	g_free (path);
	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_create (const char                                  *keyring_name,
		      const char                                  *password,
		      GnomeKeyringOperationDoneCallback            callback,
		      gpointer                                     data,
		      GDestroyNotify                               destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring_name, .secret = (char *) password };

	return keyring_start (create_keyring, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_create_sync (const char *keyring_name,
			   const char *password)
{
	const KeyringRequest request = { .keyring = (char *) keyring_name, .secret = (char *) password };

	return keyring_run (create_keyring, &request, NULL);
}

static GnomeKeyringResult
get_info (SecretService *service, const char *path, GCancellable *cancellable, GnomeKeyringInfo **info)
{
	GVariant *properties;
	GError *error = NULL;
	guint64 created = 0, modified = 0;

	properties = keyring_service_get_properties (service, path, COLLECTION_INTERFACE, cancellable, &error);
	if (properties == NULL)
		return keyring_result_from_error (error);

	*info = g_new0 (GnomeKeyringInfo, 1);
	g_variant_lookup (properties, "Locked", "b", &(*info)->is_locked);
	g_variant_lookup (properties, "Created", "t", &created);
	g_variant_lookup (properties, "Modified", "t", &modified);
	(*info)->ctime = (time_t) created;
	(*info)->mtime = (time_t) modified;
	g_variant_unref (properties);
	return GNOME_KEYRING_RESULT_OK;
}

static GnomeKeyringResult
unlock_keyring (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	GnomeKeyringInfo *info = NULL;
	char *path;
	gboolean with_prompt = request->secret == NULL;

	service = keyring_service_open (SECRET_SERVICE_OPEN_SESSION, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, request->keyring, cancellable, &path);
	if (result == GNOME_KEYRING_RESULT_OK)
		result = get_info (service, path, cancellable, &info);
	if (result == GNOME_KEYRING_RESULT_OK && !info->is_locked)
		result = GNOME_KEYRING_RESULT_ALREADY_UNLOCKED;

	if (result == GNOME_KEYRING_RESULT_OK && !with_prompt) {
		GVariant *password, *answer;
		GError *error = NULL;

		password = encode_password (service, request->secret);
		answer = keyring_service_call (service, SERVICE_PATH, PASSWORD_INTERFACE, "UnlockWithMasterPassword",
					       g_variant_new ("(o@(oayays))", path, password), cancellable, &error);
		g_variant_unref (password);
		if (answer != NULL)
			g_variant_unref (answer);
		else if (password_unsupported (&error))
			with_prompt = TRUE;
		else
			result = keyring_result_from_error (error);
	}
	if (result == GNOME_KEYRING_RESULT_OK && with_prompt)
		result = keyring_unlock_path (service, path, cancellable);

	g_clear_pointer (&info, gnome_keyring_info_free);
	g_free (path);
	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_unlock (const char                                  *keyring,
		      const char                                  *password,
		      GnomeKeyringOperationDoneCallback            callback,
		      gpointer                                     data,
		      GDestroyNotify                               destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .secret = (char *) password };

	return keyring_start (unlock_keyring, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_unlock_sync (const char *keyring,
			   const char *password)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .secret = (char *) password };

	return keyring_run (unlock_keyring, &request, NULL);
}

static GnomeKeyringResult
lock_keyring (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	char *path;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, request->keyring, cancellable, &path);
	if (result == GNOME_KEYRING_RESULT_OK) {
		const char *paths[] = { path, NULL };

		result = lock_paths (service, paths, cancellable);
		g_free (path);
	}

	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_lock (const char                                  *keyring,
		    GnomeKeyringOperationDoneCallback            callback,
		    gpointer                                     data,
		    GDestroyNotify                               destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_start (lock_keyring, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_lock_sync (const char *keyring)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_run (lock_keyring, &request, NULL);
}

static GnomeKeyringResult
delete_keyring (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	char *path;

	if (request->keyring == NULL)
		return GNOME_KEYRING_RESULT_BAD_ARGUMENTS;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, request->keyring, cancellable, &path);
	if (result == GNOME_KEYRING_RESULT_OK) {
		result = keyring_delete_object (service, path, COLLECTION_INTERFACE, cancellable);
		g_free (path);
	}

	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_delete (const char                                  *keyring,
		      GnomeKeyringOperationDoneCallback            callback,
		      gpointer                                     data,
		      GDestroyNotify                               destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_start (delete_keyring, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_delete_sync (const char *keyring)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_run (delete_keyring, &request, NULL);
}

static void
free_info (gpointer info)
{
	gnome_keyring_info_free (info);
}

static GnomeKeyringResult
get_keyring_info (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	GnomeKeyringInfo *info = NULL;
	char *path;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, request->keyring, cancellable, &path);
	if (result == GNOME_KEYRING_RESULT_OK) {
		result = get_info (service, path, cancellable, &info);
		reply->value = info;
		reply->free_value = free_info;
		g_free (path);
	}

	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_get_info (const char                                  *keyring,
			GnomeKeyringOperationGetKeyringInfoCallback  callback,
			gpointer                                     data,
			GDestroyNotify                               destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_start (get_keyring_info, &request, keyring_deliver_keyring_info, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_get_info_sync (const char        *keyring,
			     GnomeKeyringInfo **info)
{
	const KeyringRequest request = { .keyring = (char *) keyring };
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (get_keyring_info, &request, &reply);
	*info = reply.value;
	return result;
}

/* The service has its own settings for locking, so there is nothing to set. */
static GnomeKeyringResult
check_keyring (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	char *path;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;
	result = keyring_find_path (service, request->keyring, cancellable, &path);
	g_free (path);
	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_set_info (const char                                  *keyring,
			GnomeKeyringInfo                            *info,
			GnomeKeyringOperationDoneCallback            callback,
			gpointer                                     data,
			GDestroyNotify                               destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_start (check_keyring, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_set_info_sync (const char       *keyring,
			     GnomeKeyringInfo *info)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_run (check_keyring, &request, NULL);
}

static void
free_ids (gpointer ids)
{
	g_list_free (ids);
}

static GnomeKeyringResult
list_item_ids (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	GVariant *properties;
	GVariantIter *items = NULL;
	GError *error = NULL;
	GList *ids = NULL;
	const char *item;
	char *path;
	guint32 id;

	service = keyring_service_open (SECRET_SERVICE_NONE, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, request->keyring, cancellable, &path);
	if (result == GNOME_KEYRING_RESULT_OK) {
		properties = keyring_service_get_properties (service, path, COLLECTION_INTERFACE, cancellable, &error);
		g_free (path);
		if (properties == NULL) {
			result = keyring_result_from_error (error);
		} else {
			if (g_variant_lookup (properties, "Items", "ao", &items)) {
				while (g_variant_iter_next (items, "&o", &item)) {
					id = keyring_id_from_path (item);
					if (id != 0)
						ids = g_list_prepend (ids, GUINT_TO_POINTER (id));
				}
				g_variant_iter_free (items);
			}
			reply->value = g_list_reverse (ids);
			reply->free_value = free_ids;
			g_variant_unref (properties);
		}
	}

	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_list_item_ids (const char                                  *keyring,
			     GnomeKeyringOperationGetListCallback         callback,
			     gpointer                                     data,
			     GDestroyNotify                               destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring };

	return keyring_start (list_item_ids, &request, keyring_deliver_list, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_list_item_ids_sync (const char  *keyring,
				  GList      **ids)
{
	const KeyringRequest request = { .keyring = (char *) keyring };
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (list_item_ids, &request, &reply);
	*ids = reply.value;
	return result;
}
