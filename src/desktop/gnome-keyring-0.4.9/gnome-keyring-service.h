/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring-service.h - talking to the password service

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

#ifndef GNOME_KEYRING_SERVICE_H
#define GNOME_KEYRING_SERVICE_H

#include <libsecret/secret.h>

#include "gnome-keyring.h"

#define SERVICE_INTERFACE "org.freedesktop.Secret.Service"
#define COLLECTION_INTERFACE "org.freedesktop.Secret.Collection"
#define ITEM_INTERFACE "org.freedesktop.Secret.Item"
/* GNOME's own interface for unlocking and creating a keyring with a password instead of a prompt */
#define PASSWORD_INTERFACE "org.gnome.keyring.InternalUnsupportedGuiltRiddenInterface"

/* Every operation opens the service anew, because a shared object doesn't notice a restarted
   service until the program runs its main loop. Only SECRET_SERVICE_OPEN_SESSION allows passing secrets. */
SecretService *keyring_service_open (SecretServiceFlags flags, GCancellable *cancellable, GnomeKeyringResult *result);
void keyring_service_close (SecretService *service);

/* The password service's own object */
#define SERVICE_PATH "/org/freedesktop/secrets"

/* Frees the error. */
GnomeKeyringResult keyring_result_from_error (GError *error);

GVariant *keyring_service_call (SecretService *service, const char *path, const char *interface, const char *method,
				GVariant *args, GCancellable *cancellable, GError **error);

/* The properties as an a{sv}, or NULL when there is no such object or the service failed */
GVariant *keyring_service_get_properties (SecretService *service, const char *path, const char *interface,
					  GCancellable *cancellable, GError **error);
gboolean keyring_service_set_property (SecretService *service, const char *path, const char *interface,
				       const char *property, GVariant *value, GCancellable *cancellable, GError **error);

/* The object path of a keyring. A NULL name means the default keyring. */
GnomeKeyringResult keyring_find_path (SecretService *service, const char *name, GCancellable *cancellable, char **path);
/* The name of the keyring that holds an item, or that a collection's path stands for */
char *keyring_name_from_path (const char *path);
/* The number of an item, or 0 for an item of a service that doesn't number them */
guint32 keyring_id_from_path (const char *path);

/* Asks the user for the password when the object is locked. */
GnomeKeyringResult keyring_unlock_path (SecretService *service, const char *path, GCancellable *cancellable);

/* Asks the user for a password for the new keyring. The alias may be NULL. */
GnomeKeyringResult keyring_create_with_prompt (SecretService *service, const char *name, const char *alias,
					       GCancellable *cancellable, char **path);

GnomeKeyringResult keyring_delete_object (SecretService *service, const char *path, const char *interface, GCancellable *cancellable);

#endif /* GNOME_KEYRING_SERVICE_H */
