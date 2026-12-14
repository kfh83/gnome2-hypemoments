/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring-attributes.h - how the password service stores attributes and types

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

#ifndef GNOME_KEYRING_ATTRIBUTES_H
#define GNOME_KEYRING_ATTRIBUTES_H

#include "gnome-keyring.h"

/* The service stores the type of an item as an attribute with this name. */
#define SCHEMA_ATTRIBUTE "xdg:schema"

const char *keyring_schema_from_type (GnomeKeyringItemType type);
/* The type in an item's a{ss}. An item that another program gave a type of its own is a generic secret. */
GnomeKeyringItemType keyring_type_from_attributes (GVariant *attributes);

gboolean keyring_attributes_valid (GnomeKeyringAttributeList *attributes);

/* The a{ss} to search with */
GVariant *keyring_attributes_to_query (GnomeKeyringAttributeList *attributes);
/* The a{ss} to store in an item with that schema */
GVariant *keyring_attributes_to_item (GnomeKeyringAttributeList *attributes, const char *schema);
GnomeKeyringAttributeList *keyring_attributes_from_item (GVariant *attributes);

/* How many attributes an item has besides the ones that this library adds */
guint keyring_attributes_count (GVariant *attributes);

#endif /* GNOME_KEYRING_ATTRIBUTES_H */
