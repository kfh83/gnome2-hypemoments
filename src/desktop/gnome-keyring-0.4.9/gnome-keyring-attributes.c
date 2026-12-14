/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring-attributes.c - how the password service stores attributes and types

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
#include <glib.h>

#include "gnome-keyring-attributes.h"

/* The service only stores strings. An empty attribute with this prefix says that the attribute named behind it is a number. */
#define NUMBER_PREFIX "gnome-keyring-1:uint32:"

#define GENERIC_SCHEMA "org.freedesktop.Secret.Generic"
#define NETWORK_SCHEMA "org.gnome.keyring.NetworkPassword"
#define NOTE_SCHEMA "org.gnome.keyring.Note"

const char *
keyring_schema_from_type (GnomeKeyringItemType type)
{
	switch (type) {
	case GNOME_KEYRING_ITEM_NETWORK_PASSWORD:
		return NETWORK_SCHEMA;
	case GNOME_KEYRING_ITEM_NOTE:
		return NOTE_SCHEMA;
	default:
		return GENERIC_SCHEMA;
	}
}

GnomeKeyringItemType
keyring_type_from_attributes (GVariant *attributes)
{
	const char *schema;

	if (!g_variant_lookup (attributes, SCHEMA_ATTRIBUTE, "&s", &schema))
		return GNOME_KEYRING_ITEM_GENERIC_SECRET;
	if (strcmp (schema, NETWORK_SCHEMA) == 0)
		return GNOME_KEYRING_ITEM_NETWORK_PASSWORD;
	if (strcmp (schema, NOTE_SCHEMA) == 0)
		return GNOME_KEYRING_ITEM_NOTE;
	return GNOME_KEYRING_ITEM_GENERIC_SECRET;
}

gboolean
keyring_attributes_valid (GnomeKeyringAttributeList *attributes)
{
	guint i;

	for (i = 0; i < attributes->len; i++) {
		const GnomeKeyringAttribute *attribute = &gnome_keyring_attribute_list_index (attributes, i);

		if (attribute->name == NULL || !g_utf8_validate (attribute->name, -1, NULL))
			return FALSE;
		if (attribute->type == GNOME_KEYRING_ATTRIBUTE_TYPE_STRING) {
			if (attribute->value.string != NULL && !g_utf8_validate (attribute->value.string, -1, NULL))
				return FALSE;
		} else if (attribute->type != GNOME_KEYRING_ATTRIBUTE_TYPE_UINT32) {
			return FALSE;
		}
	}
	return TRUE;
}

static void
add_values (GVariantBuilder *builder, GnomeKeyringAttributeList *attributes)
{
	guint i;

	for (i = 0; i < attributes->len; i++) {
		const GnomeKeyringAttribute *attribute = &gnome_keyring_attribute_list_index (attributes, i);

		if (attribute->type == GNOME_KEYRING_ATTRIBUTE_TYPE_STRING) {
			g_variant_builder_add (builder, "{ss}", attribute->name,
					       attribute->value.string != NULL ? attribute->value.string : "");
		} else {
			char number[16];

			g_snprintf (number, sizeof (number), "%" G_GUINT32_FORMAT, attribute->value.integer);
			g_variant_builder_add (builder, "{ss}", attribute->name, number);
		}
	}
}

/* Other programs store a network password's port without the mark. */
static gboolean
is_known_number (const char *schema, const char *name)
{
	return schema != NULL && strcmp (schema, NETWORK_SCHEMA) == 0 && strcmp (name, "port") == 0;
}

static gboolean
is_internal (const char *name)
{
	return strcmp (name, SCHEMA_ATTRIBUTE) == 0 || g_str_has_prefix (name, NUMBER_PREFIX);
}

GVariant *
keyring_attributes_to_query (GnomeKeyringAttributeList *attributes)
{
	GVariantBuilder builder;

	g_variant_builder_init (&builder, G_VARIANT_TYPE ("a{ss}"));
	add_values (&builder, attributes);
	return g_variant_builder_end (&builder);
}

GVariant *
keyring_attributes_to_item (GnomeKeyringAttributeList *attributes, const char *schema)
{
	GVariantBuilder builder;
	guint i;

	g_variant_builder_init (&builder, G_VARIANT_TYPE ("a{ss}"));
	add_values (&builder, attributes);
	for (i = 0; i < attributes->len; i++) {
		const GnomeKeyringAttribute *attribute = &gnome_keyring_attribute_list_index (attributes, i);

		if (attribute->type == GNOME_KEYRING_ATTRIBUTE_TYPE_UINT32 && !is_known_number (schema, attribute->name)) {
			char *mark = g_strconcat (NUMBER_PREFIX, attribute->name, NULL);

			g_variant_builder_add (&builder, "{ss}", mark, "");
			g_free (mark);
		}
	}
	g_variant_builder_add (&builder, "{ss}", SCHEMA_ATTRIBUTE, schema);
	return g_variant_builder_end (&builder);
}

GnomeKeyringAttributeList *
keyring_attributes_from_item (GVariant *attributes)
{
	GnomeKeyringAttributeList *list = gnome_keyring_attribute_list_new ();
	GVariantIter iter;
	const char *name, *value, *schema = NULL;

	g_variant_lookup (attributes, SCHEMA_ATTRIBUTE, "&s", &schema);

	g_variant_iter_init (&iter, attributes);
	while (g_variant_iter_next (&iter, "{&s&s}", &name, &value)) {
		guint64 number;
		gboolean is_number;

		if (is_internal (name))
			continue;

		is_number = is_known_number (schema, name);
		if (!is_number) {
			char *mark = g_strconcat (NUMBER_PREFIX, name, NULL);

			is_number = g_variant_lookup (attributes, mark, "&s", NULL);
			g_free (mark);
		}
		if (is_number && g_ascii_string_to_unsigned (value, 10, 0, G_MAXUINT32, &number, NULL))
			gnome_keyring_attribute_list_append_uint32 (list, name, (guint32) number);
		else
			gnome_keyring_attribute_list_append_string (list, name, value);
	}
	return list;
}

guint
keyring_attributes_count (GVariant *attributes)
{
	GVariantIter iter;
	const char *name;
	guint count = 0;

	g_variant_iter_init (&iter, attributes);
	while (g_variant_iter_next (&iter, "{&s&s}", &name, NULL))
		if (!is_internal (name))
			count++;
	return count;
}
