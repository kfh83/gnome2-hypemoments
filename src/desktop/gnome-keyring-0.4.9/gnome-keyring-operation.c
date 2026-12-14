/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* gnome-keyring-operation.c - running requests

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

#include "gnome-keyring-attributes.h"
#include "gnome-keyring-operation.h"

typedef struct {
	GCancellable *cancellable;
	KeyringDeliver deliver;
	GCallback callback;
	gpointer data;
	GDestroyNotify destroy_data;
} KeyringOperation;

/* A cancelled operation ends before its thread does, so the thread has data of its own. */
typedef struct {
	KeyringWork work;
	KeyringRequest request;
} KeyringJob;

typedef struct {
	GnomeKeyringResult result;
	KeyringReply reply;
} KeyringOutcome;

void
keyring_deliver_done (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data)
{
	((GnomeKeyringOperationDoneCallback) callback) (result, data);
}

void
keyring_deliver_string (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data)
{
	((GnomeKeyringOperationGetStringCallback) callback) (result, reply->value, data);
}

void
keyring_deliver_number (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data)
{
	((GnomeKeyringOperationGetIntCallback) callback) (result, reply->number, data);
}

void
keyring_deliver_list (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data)
{
	((GnomeKeyringOperationGetListCallback) callback) (result, reply->value, data);
}

void
keyring_deliver_keyring_info (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data)
{
	((GnomeKeyringOperationGetKeyringInfoCallback) callback) (result, reply->value, data);
}

void
keyring_deliver_item_info (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data)
{
	((GnomeKeyringOperationGetItemInfoCallback) callback) (result, reply->value, data);
}

void
keyring_deliver_attributes (GCallback callback, GnomeKeyringResult result, const KeyringReply *reply, gpointer data)
{
	((GnomeKeyringOperationGetAttributesCallback) callback) (result, reply->value, data);
}

static gboolean
string_valid (const char *string)
{
	return string == NULL || g_utf8_validate (string, -1, NULL);
}

static GnomeKeyringResult
do_work (KeyringWork work, const KeyringRequest *request, KeyringReply *reply, GCancellable *cancellable)
{
	if (!string_valid (request->keyring) || !string_valid (request->display_name) || !string_valid (request->secret) ||
	    (request->attributes != NULL && !keyring_attributes_valid (request->attributes)))
		return GNOME_KEYRING_RESULT_BAD_ARGUMENTS;
	return work (request, reply, cancellable);
}

static void
job_free (KeyringJob *job)
{
	g_free (job->request.keyring);
	g_free (job->request.display_name);
	gnome_keyring_free_password (job->request.secret);
	gnome_keyring_attribute_list_free (job->request.attributes);
	g_free (job);
}

static void
outcome_free (KeyringOutcome *outcome)
{
	if (outcome->reply.value != NULL)
		outcome->reply.free_value (outcome->reply.value);
	g_free (outcome);
}

static void
run_job (GTask *task, gpointer source, gpointer task_data, GCancellable *cancellable)
{
	KeyringJob *job = task_data;
	KeyringOutcome *outcome = g_new0 (KeyringOutcome, 1);

	outcome->result = do_work (job->work, &job->request, &outcome->reply, cancellable);
	g_task_return_pointer (task, outcome, (GDestroyNotify) G_CALLBACK (outcome_free));
}

static void
job_done (GObject *source, GAsyncResult *task, gpointer data)
{
	KeyringOperation *operation = data;
	KeyringOutcome *outcome = g_task_propagate_pointer (G_TASK (task), NULL);

	/* The only error that the task reports by itself is that it was cancelled. */
	if (outcome == NULL) {
		const KeyringReply no_reply = { 0 };

		operation->deliver (operation->callback, GNOME_KEYRING_RESULT_CANCELLED, &no_reply, operation->data);
	} else {
		operation->deliver (operation->callback, outcome->result, &outcome->reply, operation->data);
		outcome_free (outcome);
	}

	if (operation->destroy_data != NULL)
		operation->destroy_data (operation->data);
	g_object_unref (operation->cancellable);
	g_free (operation);
}

gpointer
keyring_start (KeyringWork work, const KeyringRequest *request, KeyringDeliver deliver,
	       GCallback callback, gpointer data, GDestroyNotify destroy_data)
{
	KeyringOperation *operation = g_new0 (KeyringOperation, 1);
	KeyringJob *job = g_new0 (KeyringJob, 1);
	GTask *task;

	operation->cancellable = g_cancellable_new ();
	operation->deliver = deliver;
	operation->callback = callback;
	operation->data = data;
	operation->destroy_data = destroy_data;

	job->work = work;
	job->request = *request;
	job->request.keyring = g_strdup (request->keyring);
	job->request.display_name = g_strdup (request->display_name);
	job->request.secret = g_strdup (request->secret);
	job->request.attributes = gnome_keyring_attribute_list_copy (request->attributes);

	task = g_task_new (NULL, operation->cancellable, job_done, operation);
	g_task_set_source_tag (task, keyring_start);
	g_task_set_task_data (task, job, (GDestroyNotify) G_CALLBACK (job_free));
	g_task_set_return_on_cancel (task, TRUE);
	g_task_run_in_thread (task, run_job);
	g_object_unref (task);

	return operation;
}

void
gnome_keyring_cancel_request (gpointer request)
{
	KeyringOperation *operation = request;

	g_cancellable_cancel (operation->cancellable);
}

GnomeKeyringResult
keyring_run (KeyringWork work, const KeyringRequest *request, KeyringReply *reply)
{
	KeyringReply no_reply = { 0 };

	if (reply == NULL)
		reply = &no_reply;
	return do_work (work, request, reply, NULL);
}
