/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring-operation.h - running requests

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

#ifndef GNOME_KEYRING_OPERATION_H
#define GNOME_KEYRING_OPERATION_H

#include <gio/gio.h>

#include "gnome-keyring.h"

/* What a program asked for. Each request uses the fields that it needs. */
typedef struct {
	char *keyring;
	guint32 id;
	GnomeKeyringItemType type;
	char *display_name;
	/* The secret of an item, or the password of a keyring */
	char *secret;
	GnomeKeyringAttributeList *attributes;
	gboolean update_if_exists;
} KeyringRequest;

typedef struct {
	gpointer value;
	GDestroyNotify free_value;
	guint32 number;
} KeyringReply;

/* Does the request and waits for the service. Runs in another thread when the program gave a callback. */
typedef GnomeKeyringResult (*KeyringWork) (const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable);

/* Calls the program's callback. The reply is still the library's. */
typedef void (*KeyringDeliver) (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);

void keyring_deliver_done (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);
void keyring_deliver_string (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);
void keyring_deliver_number (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);
void keyring_deliver_list (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);
void keyring_deliver_keyring_info (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);
void keyring_deliver_item_info (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);
void keyring_deliver_attributes (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data);

/* Copies the request, and returns the handle for gnome_keyring_cancel_request. */
gpointer keyring_start (KeyringWork work, const KeyringRequest *request, KeyringDeliver deliver,
			GCallback callback, gpointer data, GDestroyNotify destroy_data);

/* The caller owns the value in the reply. The reply may be NULL when the work has none. */
GnomeKeyringResult keyring_run (KeyringWork work, const KeyringRequest *request, KeyringReply *reply);

#endif /* GNOME_KEYRING_OPERATION_H */
