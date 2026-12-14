/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring-items.c - library to talk to the password service: the items of a keyring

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

#include <stdarg.h>
#include <gio/gio.h>

#include "gnome-keyring.h"
#include "gnome-keyring-attributes.h"
#include "gnome-keyring-operation.h"
#include "gnome-keyring-private.h"
#include "gnome-keyring-service.h"

#define NEW_DEFAULT_KEYRING "default"

/* An item that a search found */
typedef struct {
	char *path;
	GVariant *attributes;
	guint extra_attributes;
	gboolean locked;
} Match;

static void
match_free (gpointer data)
{
	Match *match = data;

	g_free (match->path);
	g_variant_unref (match->attributes);
	g_free (match);
}

static gint
compare_matches (gconstpointer a, gconstpointer b)
{
	const Match *match_a = *(Match *const *) a, *match_b = *(Match *const *) b;

	return (match_a->extra_attributes > match_b->extra_attributes) - (match_a->extra_attributes < match_b->extra_attributes);
}

static Match *
match_new (SecretService *service, const char *path, GnomeKeyringItemType type, guint n_wanted, GCancellable *cancellable)
{
	GVariant *properties, *attributes;
	Match *match = NULL;

	/* An item that another program just deleted is no match. */
	properties = keyring_service_get_properties (service, path, ITEM_INTERFACE, cancellable, NULL);
	if (properties == NULL)
		return NULL;

	attributes = g_variant_lookup_value (properties, "Attributes", G_VARIANT_TYPE ("a{ss}"));
	if (attributes != NULL && keyring_type_from_attributes (attributes) == type) {
		guint count = keyring_attributes_count (attributes);

		match = g_new0 (Match, 1);
		match->path = g_strdup (path);
		match->attributes = g_variant_ref (attributes);
		match->extra_attributes = count > n_wanted ? count - n_wanted : 0;
		g_variant_lookup (properties, "Locked", "b", &match->locked);
	}
	g_clear_pointer (&attributes, g_variant_unref);
	g_variant_unref (properties);
	return match;
}

/* Finds the items of that type with at least these attributes, in one collection or in all of them. */
static GnomeKeyringResult
search (SecretService *service, const char *collection, GnomeKeyringItemType type, GnomeKeyringAttributeList *attributes,
	GCancellable *cancellable, GPtrArray **matches)
{
	GVariant *query, *reply;
	GError *error = NULL;
	gsize i;

	query = keyring_attributes_to_query (attributes);
	reply = keyring_service_call (service, collection != NULL ? collection : SERVICE_PATH,
				      collection != NULL ? COLLECTION_INTERFACE : SERVICE_INTERFACE, "SearchItems",
				      g_variant_new ("(@a{ss})", query), cancellable, &error);
	if (reply == NULL)
		return keyring_result_from_error (error);

	/* The service answers with two lists, for unlocked and for locked items. A collection answers with one. */
	*matches = g_ptr_array_new_with_free_func (match_free);
	for (i = 0; i < g_variant_n_children (reply); i++) {
		GVariant *paths = g_variant_get_child_value (reply, i);
		GVariantIter iter;
		const char *path;

		g_variant_iter_init (&iter, paths);
		while (g_variant_iter_next (&iter, "&o", &path)) {
			Match *match = match_new (service, path, type, attributes->len, cancellable);

			if (match != NULL)
				g_ptr_array_add (*matches, match);
		}
		g_variant_unref (paths);
	}
	g_variant_unref (reply);
	return GNOME_KEYRING_RESULT_OK;
}

/* Replaces each match's attributes, because the service only tells hashes of them while an item is locked. */
static void
unlock_matches (SecretService *service, GPtrArray *matches, GnomeKeyringItemType type, guint n_wanted, GCancellable *cancellable)
{
	GPtrArray *locked = g_ptr_array_new ();
	char **unlocked_paths = NULL;
	guint i;

	for (i = 0; i < matches->len; i++) {
		const Match *match = g_ptr_array_index (matches, i);

		if (match->locked)
			g_ptr_array_add (locked, match->path);
	}
	if (locked->len > 0) {
		g_ptr_array_add (locked, NULL);
		/* Items that the user doesn't unlock are left out below. */
		secret_service_unlock_dbus_paths_sync (service, (const char **) locked->pdata, cancellable, &unlocked_paths, NULL);
		g_strfreev (unlocked_paths);

		for (i = matches->len; i-- > 0;) {
			const Match *match = g_ptr_array_index (matches, i);
			Match *unlocked;

			if (!match->locked)
				continue;
			unlocked = match_new (service, match->path, type, n_wanted, cancellable);
			if (unlocked != NULL && !unlocked->locked) {
				match_free (g_ptr_array_index (matches, i));
				g_ptr_array_index (matches, i) = unlocked;
			} else {
				g_clear_pointer (&unlocked, match_free);
				g_ptr_array_remove_index (matches, i);
			}
		}
	}
	g_ptr_array_free (locked, TRUE);
}

static void
free_found_list (gpointer found)
{
	gnome_keyring_found_list_free (found);
}

static GnomeKeyringResult
find_items (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	GPtrArray *matches = NULL;
	GList *list = NULL;
	guint i;

	if (request->attributes == NULL)
		return GNOME_KEYRING_RESULT_BAD_ARGUMENTS;

	service = keyring_service_open (SECRET_SERVICE_OPEN_SESSION, cancellable, &result);
	if (service == NULL)
		return result;

	result = search (service, NULL, request->type, request->attributes, cancellable, &matches);
	if (result != GNOME_KEYRING_RESULT_OK) {
		keyring_service_close (service);
		return result;
	}
	unlock_matches (service, matches, request->type, request->attributes->len, cancellable);

	/* The closest match comes first. */
	g_ptr_array_sort (matches, compare_matches);

	for (i = 0; i < matches->len; i++) {
		const Match *match = g_ptr_array_index (matches, i);
		SecretValue *secret;
		const char *text;

		secret = secret_service_get_secret_for_dbus_path_sync (service, match->path, cancellable, NULL);
		text = secret != NULL ? secret_value_get_text (secret) : NULL;
		if (text != NULL) {
			GnomeKeyringFound *found = g_new0 (GnomeKeyringFound, 1);

			found->keyring = keyring_name_from_path (match->path);
			found->item_id = keyring_id_from_path (match->path);
			found->attributes = keyring_attributes_from_item (match->attributes);
			found->secret = g_strdup (text);
			list = g_list_prepend (list, found);
		}
		if (secret != NULL)
			secret_value_unref (secret);
	}
	g_ptr_array_unref (matches);
	keyring_service_close (service);

	reply->value = g_list_reverse (list);
	reply->free_value = free_found_list;
	/* Nothing found and nothing allowed are the same result in this library. */
	return list != NULL ? GNOME_KEYRING_RESULT_OK : GNOME_KEYRING_RESULT_DENIED;
}

gpointer
gnome_keyring_find_items (GnomeKeyringItemType                  type,
			  GnomeKeyringAttributeList            *attributes,
			  GnomeKeyringOperationGetListCallback  callback,
			  gpointer                              data,
			  GDestroyNotify                        destroy_data)
{
	const KeyringRequest request = { .type = type, .attributes = attributes };

	return keyring_start (find_items, &request, keyring_deliver_list, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_find_items_sync (GnomeKeyringItemType        type,
			       GnomeKeyringAttributeList  *attributes,
			       GList                     **found)
{
	const KeyringRequest request = { .type = type, .attributes = attributes };
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (find_items, &request, &reply);
	*found = reply.value;
	return result;
}

/* Returns NULL when an attribute has an unknown type, because then nothing says how to read the next one. */
static GnomeKeyringAttributeList *
make_attribute_list_va (va_list args)
{
	GnomeKeyringAttributeList *attributes = gnome_keyring_attribute_list_new ();
	const char *name;

	while ((name = va_arg (args, const char *)) != NULL) {
		switch (va_arg (args, GnomeKeyringAttributeType)) {
		case GNOME_KEYRING_ATTRIBUTE_TYPE_STRING:
			gnome_keyring_attribute_list_append_string (attributes, name, va_arg (args, const char *));
			break;
		case GNOME_KEYRING_ATTRIBUTE_TYPE_UINT32:
			gnome_keyring_attribute_list_append_uint32 (attributes, name, va_arg (args, guint32));
			break;
		default:
			gnome_keyring_attribute_list_free (attributes);
			return NULL;
		}
	}
	return attributes;
}

gpointer
gnome_keyring_find_itemsv (GnomeKeyringItemType                  type,
			   GnomeKeyringOperationGetListCallback  callback,
			   gpointer                              data,
			   GDestroyNotify                        destroy_data,
			   ...)
{
	GnomeKeyringAttributeList *attributes;
	gpointer operation;
	va_list args;

	va_start (args, destroy_data);
	attributes = make_attribute_list_va (args);
	va_end (args);

	operation = gnome_keyring_find_items (type, attributes, callback, data, destroy_data);
	gnome_keyring_attribute_list_free (attributes);
	return operation;
}

GnomeKeyringResult
gnome_keyring_find_itemsv_sync (GnomeKeyringItemType        type,
				GList                     **found,
				...)
{
	GnomeKeyringAttributeList *attributes;
	GnomeKeyringResult result;
	va_list args;

	va_start (args, found);
	attributes = make_attribute_list_va (args);
	va_end (args);

	result = gnome_keyring_find_items_sync (type, attributes, found);
	gnome_keyring_attribute_list_free (attributes);
	return result;
}

static GnomeKeyringResult
set_secret (SecretService *service, const char *path, const char *secret, GCancellable *cancellable)
{
	SecretValue *value = secret_value_new (secret, -1, "text/plain");
	GError *error = NULL;
	GVariant *reply;

	reply = keyring_service_call (service, path, ITEM_INTERFACE, "SetSecret",
				      g_variant_new ("(@(oayays))", secret_service_encode_dbus_secret (service, value)),
				      cancellable, &error);
	secret_value_unref (value);
	if (reply == NULL)
		return keyring_result_from_error (error);
	g_variant_unref (reply);
	return GNOME_KEYRING_RESULT_OK;
}

static GnomeKeyringResult
set_property (SecretService *service, const char *path, const char *property, GVariant *value, GCancellable *cancellable)
{
	GError *error = NULL;

	if (!keyring_service_set_property (service, path, ITEM_INTERFACE, property, value, cancellable, &error))
		return keyring_result_from_error (error);
	return GNOME_KEYRING_RESULT_OK;
}

static GnomeKeyringResult
create_item_in (SecretService *service, const char *collection, const KeyringRequest *request, KeyringReply *reply,
		GCancellable *cancellable)
{
	GnomeKeyringResult result;
	GPtrArray *matches;
	GHashTable *properties;
	SecretValue *value;
	GError *error = NULL;
	char *path = NULL;
	guint i;

	/* The service has an update of its own, but it overwrites an item that has more attributes than the new one. */
	if (request->update_if_exists) {
		result = search (service, collection, request->type, request->attributes, cancellable, &matches);
		if (result != GNOME_KEYRING_RESULT_OK)
			return result;
		for (i = 0; i < matches->len && path == NULL; i++) {
			const Match *match = g_ptr_array_index (matches, i);

			if (match->extra_attributes == 0)
				path = g_strdup (match->path);
		}
		g_ptr_array_unref (matches);
	}

	if (path != NULL) {
		result = set_secret (service, path, request->secret, cancellable);
		if (result == GNOME_KEYRING_RESULT_OK)
			result = set_property (service, path, "Label", g_variant_new_string (request->display_name), cancellable);
	} else {
		properties = g_hash_table_new_full (g_str_hash, g_str_equal, NULL, (GDestroyNotify) G_CALLBACK (g_variant_unref));
		g_hash_table_insert (properties, ITEM_INTERFACE ".Label",
				     g_variant_ref_sink (g_variant_new_string (request->display_name)));
		g_hash_table_insert (properties, ITEM_INTERFACE ".Attributes",
				     g_variant_ref_sink (keyring_attributes_to_item (request->attributes,
										     keyring_schema_from_type (request->type))));
		value = secret_value_new (request->secret, -1, "text/plain");
		path = secret_service_create_item_dbus_path_sync (service, collection, properties, value,
								  SECRET_ITEM_CREATE_NONE, cancellable, &error);
		secret_value_unref (value);
		g_hash_table_unref (properties);
		result = path != NULL ? GNOME_KEYRING_RESULT_OK : keyring_result_from_error (error);
	}

	if (result == GNOME_KEYRING_RESULT_OK)
		reply->number = keyring_id_from_path (path);
	g_free (path);
	return result;
}

static GnomeKeyringResult
create_item (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	SecretService *service;
	GnomeKeyringResult result;
	char *collection;

	if (request->type >= GNOME_KEYRING_ITEM_LAST_TYPE || request->display_name == NULL ||
	    request->secret == NULL || request->attributes == NULL)
		return GNOME_KEYRING_RESULT_BAD_ARGUMENTS;

	service = keyring_service_open (SECRET_SERVICE_OPEN_SESSION, cancellable, &result);
	if (service == NULL)
		return result;

	result = keyring_find_path (service, request->keyring, cancellable, &collection);
	if (result == GNOME_KEYRING_RESULT_NO_SUCH_KEYRING && request->keyring == NULL)
		result = keyring_create_with_prompt (service, NEW_DEFAULT_KEYRING, "default", cancellable, &collection);
	if (result == GNOME_KEYRING_RESULT_OK)
		result = keyring_unlock_path (service, collection, cancellable);
	if (result == GNOME_KEYRING_RESULT_OK)
		result = create_item_in (service, collection, request, reply, cancellable);

	g_free (collection);
	keyring_service_close (service);
	return result;
}

gpointer
gnome_keyring_item_create (const char                          *keyring,
			   GnomeKeyringItemType                 type,
			   const char                          *display_name,
			   GnomeKeyringAttributeList           *attributes,
			   const char                          *secret,
			   gboolean                             update_if_exists,
			   GnomeKeyringOperationGetIntCallback  callback,
			   gpointer                             data,
			   GDestroyNotify                       destroy_data)
{
	const KeyringRequest request = {
		.keyring = (char *) keyring, .type = type, .display_name = (char *) display_name,
		.attributes = attributes, .secret = (char *) secret, .update_if_exists = update_if_exists
	};

	return keyring_start (create_item, &request, keyring_deliver_number, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_create_sync (const char                                 *keyring,
				GnomeKeyringItemType                        type,
				const char                                 *display_name,
				GnomeKeyringAttributeList                  *attributes,
				const char                                 *secret,
				gboolean                                    update_if_exists,
				guint32                                    *item_id)
{
	const KeyringRequest request = {
		.keyring = (char *) keyring, .type = type, .display_name = (char *) display_name,
		.attributes = attributes, .secret = (char *) secret, .update_if_exists = update_if_exists
	};
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (create_item, &request, &reply);
	*item_id = reply.number;
	return result;
}

typedef struct {
	SecretService *service;
	char *path;
	GVariant *properties;
} OpenItem;

static void
close_item (OpenItem *item)
{
	g_clear_pointer (&item->properties, g_variant_unref);
	g_free (item->path);
	keyring_service_close (item->service);
}

/* Finds and unlocks an item. The caller closes it when the result is OK. */
static GnomeKeyringResult
open_item (const KeyringRequest *request, GCancellable *cancellable, OpenItem *item)
{
	GnomeKeyringResult result;
	char *collection;

	item->path = NULL;
	item->properties = NULL;
	item->service = keyring_service_open (SECRET_SERVICE_OPEN_SESSION, cancellable, &result);
	if (item->service == NULL)
		return result;

	result = keyring_find_path (item->service, request->keyring, cancellable, &collection);
	if (result == GNOME_KEYRING_RESULT_OK) {
		item->path = g_strdup_printf ("%s/%" G_GUINT32_FORMAT, collection, request->id);
		item->properties = keyring_service_get_properties (item->service, item->path, ITEM_INTERFACE, cancellable, NULL);
		if (item->properties == NULL)
			result = GNOME_KEYRING_RESULT_DENIED;
		g_free (collection);
	}
	if (result == GNOME_KEYRING_RESULT_OK) {
		gboolean locked = FALSE;

		g_variant_lookup (item->properties, "Locked", "b", &locked);
		if (locked) {
			result = keyring_unlock_path (item->service, item->path, cancellable);
			/* The service tells the attributes and the label of a locked item only after unlocking it. */
			g_clear_pointer (&item->properties, g_variant_unref);
			if (result == GNOME_KEYRING_RESULT_OK) {
				item->properties = keyring_service_get_properties (item->service, item->path, ITEM_INTERFACE,
										   cancellable, NULL);
				if (item->properties == NULL)
					result = GNOME_KEYRING_RESULT_DENIED;
			}
		}
	}

	if (result != GNOME_KEYRING_RESULT_OK)
		close_item (item);
	return result;
}

static GVariant *
get_attributes (OpenItem *item)
{
	GVariant *attributes = g_variant_lookup_value (item->properties, "Attributes", G_VARIANT_TYPE ("a{ss}"));

	return attributes != NULL ? attributes : g_variant_ref_sink (g_variant_new ("a{ss}", NULL));
}

static GnomeKeyringResult
delete_item (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	OpenItem item;
	GnomeKeyringResult result;

	result = open_item (request, cancellable, &item);
	if (result != GNOME_KEYRING_RESULT_OK)
		return result;
	result = keyring_delete_object (item.service, item.path, ITEM_INTERFACE, cancellable);
	close_item (&item);
	return result;
}

gpointer
gnome_keyring_item_delete (const char                                 *keyring,
			   guint32                                     id,
			   GnomeKeyringOperationDoneCallback           callback,
			   gpointer                                    data,
			   GDestroyNotify                              destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	return keyring_start (delete_item, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_delete_sync (const char *keyring,
				guint32     id)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	return keyring_run (delete_item, &request, NULL);
}

static void
free_item_info (gpointer info)
{
	gnome_keyring_item_info_free (info);
}

static GnomeKeyringResult
get_item_info (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	OpenItem item;
	GnomeKeyringResult result;
	SecretValue *secret;
	GError *error = NULL;

	result = open_item (request, cancellable, &item);
	if (result != GNOME_KEYRING_RESULT_OK)
		return result;

	secret = secret_service_get_secret_for_dbus_path_sync (item.service, item.path, cancellable, &error);
	if (secret != NULL) {
		GnomeKeyringItemInfo *info = gnome_keyring_item_info_new ();
		GVariant *attributes = get_attributes (&item);
		guint64 created = 0, modified = 0;

		info->type = keyring_type_from_attributes (attributes);
		info->secret = g_strdup (secret_value_get_text (secret));
		g_variant_lookup (item.properties, "Label", "s", &info->display_name);
		g_variant_lookup (item.properties, "Created", "t", &created);
		g_variant_lookup (item.properties, "Modified", "t", &modified);
		info->ctime = (time_t) created;
		info->mtime = (time_t) modified;
		reply->value = info;
		reply->free_value = free_item_info;
		g_variant_unref (attributes);
		secret_value_unref (secret);
	} else {
		/* The call gives no error when the service doesn't return the secret. */
		result = error != NULL ? keyring_result_from_error (error) : GNOME_KEYRING_RESULT_DENIED;
	}
	close_item (&item);
	return result;
}

gpointer
gnome_keyring_item_get_info (const char                                 *keyring,
			     guint32                                     id,
			     GnomeKeyringOperationGetItemInfoCallback    callback,
			     gpointer                                    data,
			     GDestroyNotify                              destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	return keyring_start (get_item_info, &request, keyring_deliver_item_info, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_get_info_sync (const char            *keyring,
				  guint32                id,
				  GnomeKeyringItemInfo **info)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (get_item_info, &request, &reply);
	*info = reply.value;
	return result;
}

/* Changes only what the program set in the information. */
static GnomeKeyringResult
set_item_info (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	OpenItem item;
	GnomeKeyringResult result;
	GVariant *attributes;

	if (request->type >= GNOME_KEYRING_ITEM_LAST_TYPE && request->type != GNOME_KEYRING_ITEM_NO_TYPE)
		return GNOME_KEYRING_RESULT_BAD_ARGUMENTS;

	result = open_item (request, cancellable, &item);
	if (result != GNOME_KEYRING_RESULT_OK)
		return result;

	attributes = get_attributes (&item);
	if (request->type != GNOME_KEYRING_ITEM_NO_TYPE && request->type != keyring_type_from_attributes (attributes)) {
		GnomeKeyringAttributeList *list = keyring_attributes_from_item (attributes);

		result = set_property (item.service, item.path, "Attributes",
				       keyring_attributes_to_item (list, keyring_schema_from_type (request->type)), cancellable);
		gnome_keyring_attribute_list_free (list);
	}
	g_variant_unref (attributes);
	if (result == GNOME_KEYRING_RESULT_OK && request->display_name != NULL)
		result = set_property (item.service, item.path, "Label", g_variant_new_string (request->display_name), cancellable);
	if (result == GNOME_KEYRING_RESULT_OK && request->secret != NULL)
		result = set_secret (item.service, item.path, request->secret, cancellable);

	close_item (&item);
	return result;
}

gpointer
gnome_keyring_item_set_info (const char                                 *keyring,
			     guint32                                     id,
			     GnomeKeyringItemInfo                       *info,
			     GnomeKeyringOperationDoneCallback           callback,
			     gpointer                                    data,
			     GDestroyNotify                              destroy_data)
{
	const KeyringRequest request = {
		.keyring = (char *) keyring, .id = id, .type = info->type, .display_name = info->display_name, .secret = info->secret
	};

	return keyring_start (set_item_info, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_set_info_sync (const char           *keyring,
				  guint32               id,
				  GnomeKeyringItemInfo *info)
{
	const KeyringRequest request = {
		.keyring = (char *) keyring, .id = id, .type = info->type, .display_name = info->display_name, .secret = info->secret
	};

	return keyring_run (set_item_info, &request, NULL);
}

static void
free_attributes (gpointer attributes)
{
	gnome_keyring_attribute_list_free (attributes);
}

static GnomeKeyringResult
get_item_attributes (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	OpenItem item;
	GnomeKeyringResult result;
	GVariant *attributes;

	result = open_item (request, cancellable, &item);
	if (result != GNOME_KEYRING_RESULT_OK)
		return result;
	attributes = get_attributes (&item);
	reply->value = keyring_attributes_from_item (attributes);
	reply->free_value = free_attributes;
	g_variant_unref (attributes);
	close_item (&item);
	return GNOME_KEYRING_RESULT_OK;
}

gpointer
gnome_keyring_item_get_attributes (const char                                 *keyring,
				   guint32                                     id,
				   GnomeKeyringOperationGetAttributesCallback  callback,
				   gpointer                                    data,
				   GDestroyNotify                              destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	return keyring_start (get_item_attributes, &request, keyring_deliver_attributes, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_get_attributes_sync (const char                 *keyring,
					guint32                     id,
					GnomeKeyringAttributeList **attributes)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };
	KeyringReply reply = { 0 };
	GnomeKeyringResult result;

	result = keyring_run (get_item_attributes, &request, &reply);
	*attributes = reply.value;
	return result;
}

static GnomeKeyringResult
set_item_attributes (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	OpenItem item;
	GnomeKeyringResult result;
	GVariant *attributes;
	const char *schema;

	if (request->attributes == NULL)
		return GNOME_KEYRING_RESULT_BAD_ARGUMENTS;

	result = open_item (request, cancellable, &item);
	if (result != GNOME_KEYRING_RESULT_OK)
		return result;
	attributes = get_attributes (&item);
	/* Another program's own type stays as it is. */
	if (!g_variant_lookup (attributes, SCHEMA_ATTRIBUTE, "&s", &schema))
		schema = keyring_schema_from_type (GNOME_KEYRING_ITEM_GENERIC_SECRET);
	result = set_property (item.service, item.path, "Attributes",
			       keyring_attributes_to_item (request->attributes, schema), cancellable);
	g_variant_unref (attributes);
	close_item (&item);
	return result;
}

gpointer
gnome_keyring_item_set_attributes (const char                                 *keyring,
				   guint32                                     id,
				   GnomeKeyringAttributeList                  *attributes,
				   GnomeKeyringOperationDoneCallback           callback,
				   gpointer                                    data,
				   GDestroyNotify                              destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id, .attributes = attributes };

	return keyring_start (set_item_attributes, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_set_attributes_sync (const char                *keyring,
					guint32                    id,
					GnomeKeyringAttributeList *attributes)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id, .attributes = attributes };

	return keyring_run (set_item_attributes, &request, NULL);
}

/* The service has no access lists, so an item's list is empty and setting it only checks that the item is there. */
static GnomeKeyringResult
check_item (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	OpenItem item;
	GnomeKeyringResult result;

	result = open_item (request, cancellable, &item);
	if (result == GNOME_KEYRING_RESULT_OK)
		close_item (&item);
	return result;
}

gpointer
gnome_keyring_item_get_acl (const char                                 *keyring,
			    guint32                                     id,
			    GnomeKeyringOperationGetListCallback        callback,
			    gpointer                                    data,
			    GDestroyNotify                              destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	return keyring_start (check_item, &request, keyring_deliver_list, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_get_acl_sync (const char  *keyring,
				 guint32      id,
				 GList      **acl)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	*acl = NULL;
	return keyring_run (check_item, &request, NULL);
}

gpointer
gnome_keyring_item_set_acl (const char                                 *keyring,
			    guint32                                     id,
			    GList                                      *acl,
			    GnomeKeyringOperationDoneCallback           callback,
			    gpointer                                    data,
			    GDestroyNotify                              destroy_data)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	return keyring_start (check_item, &request, keyring_deliver_done, G_CALLBACK (callback), data, destroy_data);
}

GnomeKeyringResult
gnome_keyring_item_set_acl_sync (const char *keyring,
				 guint32     id,
				 GList      *acl)
{
	const KeyringRequest request = { .keyring = (char *) keyring, .id = id };

	return keyring_run (check_item, &request, NULL);
}
