/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/* gnome-vfs-dns-sd-local.c - services on the local network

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

#include "gnome-vfs-dns-sd-local.h"

#ifdef HAVE_AVAHI

#include <string.h>
#include <avahi-client/client.h>
#include <avahi-client/lookup.h>
#include <avahi-common/error.h>
#include <avahi-common/simple-watch.h>
#include <avahi-glib/glib-watch.h>

struct GnomeVFSLocalBrowse {
	char *type;
	GnomeVFSLocalBrowseCallback callback;
	gpointer data;
	GDestroyNotify destroy_data;
	gint stopped;

	/* Used in the main loop only. */
	AvahiServiceBrowser *browser;
	GHashTable *found; /* name to the number of interfaces that have it */
};

struct GnomeVFSLocalResolve {
	char *name;
	char *type;
	int timeout_msec;
	GnomeVFSLocalResolveCallback callback;
	gpointer data;
	GDestroyNotify destroy_data;
	gint cancelled;

	/* Used in the main loop only. */
	AvahiServiceResolver *resolver;
	guint timeout_tag;
};

/* An Avahi client isn't thread-safe, so only the main loop uses these. */
static AvahiClient *client = NULL;
static GList *browses = NULL;
static GList *resolves = NULL;
static gboolean is_connecting = FALSE;

static void connect_client (void);

/************************* what Avahi reports ***********************************/

static void
copy_address (const AvahiAddress *address, char **host)
{
	char buffer[AVAHI_ADDRESS_STR_MAX];

	*host = g_strdup (avahi_address_snprint (buffer, sizeof (buffer), address));
}

/* The form that the text has in DNS. */
static char *
copy_text (AvahiStringList *list, int *text_len)
{
	gsize size = avahi_string_list_serialize (list, NULL, 0);
	char *text = g_malloc (size);

	*text_len = avahi_string_list_serialize (list, text, size);
	return text;
}

/* Counts the interfaces a service is on. Returns TRUE when it came or went. */
static gboolean
count_service (GHashTable *found, const char *name, gboolean is_new)
{
	int count = GPOINTER_TO_INT (g_hash_table_lookup (found, name));

	if (is_new) {
		g_hash_table_insert (found, g_strdup (name), GINT_TO_POINTER (count + 1));
		return count == 0;
	}
	if (count > 1) {
		g_hash_table_insert (found, g_strdup (name), GINT_TO_POINTER (count - 1));
		return FALSE;
	}
	return g_hash_table_remove (found, name);
}

/************************* browsing ***********************************/

static void
report_service (GnomeVFSLocalBrowse *browse, GnomeVFSDNSSDServiceStatus status, const char *name)
{
	GnomeVFSDNSSDService service = { (char *) name, browse->type, "local" };

	if (!g_atomic_int_get (&browse->stopped))
		browse->callback (status, &service, browse->data);
}

static void
browser_event (AvahiServiceBrowser *browser, AvahiIfIndex interface, AvahiProtocol protocol,
	       AvahiBrowserEvent event, const char *name, const char *type, const char *domain,
	       AvahiLookupResultFlags flags, void *data)
{
	GnomeVFSLocalBrowse *browse = data;

	if (event == AVAHI_BROWSER_NEW) {
		if (count_service (browse->found, name, TRUE))
			report_service (browse, GNOME_VFS_DNS_SD_SERVICE_ADDED, name);
	} else if (event == AVAHI_BROWSER_REMOVE) {
		if (count_service (browse->found, name, FALSE))
			report_service (browse, GNOME_VFS_DNS_SD_SERVICE_REMOVED, name);
	}
}

static void
start_browser (GnomeVFSLocalBrowse *browse)
{
	if (browse->browser == NULL)
		browse->browser = avahi_service_browser_new (client, AVAHI_IF_UNSPEC, AVAHI_PROTO_UNSPEC,
							     browse->type, "local", 0, browser_event, browse);
}

static gboolean
start_browse_idle (gpointer data)
{
	GnomeVFSLocalBrowse *browse = data;

	if (g_atomic_int_get (&browse->stopped))
		return FALSE;

	browses = g_list_prepend (browses, browse);
	connect_client ();
	return FALSE;
}

static gboolean
free_browse_idle (gpointer data)
{
	GnomeVFSLocalBrowse *browse = data;

	browses = g_list_remove (browses, browse);
	if (browse->browser != NULL)
		avahi_service_browser_free (browse->browser);
	if (browse->destroy_data != NULL)
		browse->destroy_data (browse->data);
	g_hash_table_destroy (browse->found);
	g_free (browse->type);
	g_free (browse);
	return FALSE;
}

GnomeVFSLocalBrowse *
_gnome_vfs_dns_sd_local_browse (const char *type, GnomeVFSLocalBrowseCallback callback,
				gpointer data, GDestroyNotify destroy_data)
{
	GnomeVFSLocalBrowse *browse = g_new0 (GnomeVFSLocalBrowse, 1);

	browse->type = g_strdup (type);
	browse->callback = callback;
	browse->data = data;
	browse->destroy_data = destroy_data;
	browse->found = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	g_idle_add (start_browse_idle, browse);
	return browse;
}

void
_gnome_vfs_dns_sd_local_stop_browse (GnomeVFSLocalBrowse *browse)
{
	g_atomic_int_set (&browse->stopped, TRUE);
	/* Idles of one priority run in order, so this comes after the start. */
	g_idle_add (free_browse_idle, browse);
}

/************************* resolving ***********************************/

static void
free_resolve (GnomeVFSLocalResolve *resolve)
{
	resolves = g_list_remove (resolves, resolve);
	if (resolve->resolver != NULL)
		avahi_service_resolver_free (resolve->resolver);
	if (resolve->timeout_tag != 0)
		g_source_remove (resolve->timeout_tag);
	if (resolve->destroy_data != NULL)
		resolve->destroy_data (resolve->data);
	g_free (resolve->name);
	g_free (resolve->type);
	g_free (resolve);
}

static void
finish_resolve (GnomeVFSLocalResolve *resolve, GnomeVFSResult result,
		const char *host, int port, const char *text, int text_len)
{
	/* Out of the list first, because the callback may run a main loop. */
	resolves = g_list_remove (resolves, resolve);
	if (g_atomic_int_get (&resolve->cancelled))
		return;

	resolve->callback (result, host, port, text, text_len, resolve->data);
	if (!g_atomic_int_get (&resolve->cancelled))
		free_resolve (resolve);
}

static void start_resolver (GnomeVFSLocalResolve *resolve);

static void
resolver_event (AvahiServiceResolver *resolver, AvahiIfIndex interface, AvahiProtocol protocol,
		AvahiResolverEvent event, const char *name, const char *type, const char *domain,
		const char *host_name, const AvahiAddress *address, uint16_t port,
		AvahiStringList *list, AvahiLookupResultFlags flags, void *data)
{
	GnomeVFSLocalResolve *resolve = data;

	/* It gives no second answer. */
	avahi_service_resolver_free (resolver);
	resolve->resolver = NULL;

	if (event == AVAHI_RESOLVER_FOUND) {
		char *host, *text;
		int text_len;

		copy_address (address, &host);
		text = copy_text (list, &text_len);
		finish_resolve (resolve, GNOME_VFS_OK, host, port, text, text_len);
		g_free (host);
		g_free (text);
	} else if (avahi_client_errno (client) == AVAHI_ERR_TIMEOUT) {
		/* Avahi gives up after a few seconds. The caller's time may be longer. */
		start_resolver (resolve);
	} else {
		finish_resolve (resolve, GNOME_VFS_ERROR_HOST_NOT_FOUND, NULL, 0, NULL, 0);
	}
}

static void
start_resolver (GnomeVFSLocalResolve *resolve)
{
	if (resolve->resolver != NULL)
		return;

	resolve->resolver = avahi_service_resolver_new (client, AVAHI_IF_UNSPEC, AVAHI_PROTO_UNSPEC,
							resolve->name, resolve->type, "local",
							AVAHI_PROTO_INET, 0, resolver_event, resolve);
	if (resolve->resolver == NULL)
		finish_resolve (resolve, GNOME_VFS_ERROR_HOST_NOT_FOUND, NULL, 0, NULL, 0);
}

static gboolean
resolve_timeout (gpointer data)
{
	GnomeVFSLocalResolve *resolve = data;

	resolve->timeout_tag = 0;
	finish_resolve (resolve, GNOME_VFS_ERROR_HOST_NOT_FOUND, NULL, 0, NULL, 0);
	return FALSE;
}

static gboolean
start_resolve_idle (gpointer data)
{
	GnomeVFSLocalResolve *resolve = data;

	if (g_atomic_int_get (&resolve->cancelled))
		return FALSE;

	resolves = g_list_prepend (resolves, resolve);
	if (resolve->timeout_msec != 0)
		resolve->timeout_tag = g_timeout_add (resolve->timeout_msec, resolve_timeout, resolve);
	connect_client ();
	return FALSE;
}

static gboolean
free_resolve_idle (gpointer data)
{
	free_resolve (data);
	return FALSE;
}

GnomeVFSLocalResolve *
_gnome_vfs_dns_sd_local_resolve (const char *name, const char *type, int timeout_msec,
				 GnomeVFSLocalResolveCallback callback,
				 gpointer data, GDestroyNotify destroy_data)
{
	GnomeVFSLocalResolve *resolve = g_new0 (GnomeVFSLocalResolve, 1);

	resolve->name = g_strdup (name);
	resolve->type = g_strdup (type);
	resolve->timeout_msec = timeout_msec;
	resolve->callback = callback;
	resolve->data = data;
	resolve->destroy_data = destroy_data;
	g_idle_add (start_resolve_idle, resolve);
	return resolve;
}

void
_gnome_vfs_dns_sd_local_cancel_resolve (GnomeVFSLocalResolve *resolve)
{
	g_atomic_int_set (&resolve->cancelled, TRUE);
	g_idle_add (free_resolve_idle, resolve);
}

/************************* connection ***********************************/

static void
forget_client (void)
{
	GList *l;

	for (l = browses; l != NULL; l = l->next) {
		GnomeVFSLocalBrowse *browse = l->data;
		GHashTableIter iter;
		gpointer name;

		browse->browser = NULL;
		g_hash_table_iter_init (&iter, browse->found);
		while (g_hash_table_iter_next (&iter, &name, NULL)) {
			report_service (browse, GNOME_VFS_DNS_SD_SERVICE_REMOVED, name);
			g_hash_table_iter_remove (&iter);
		}
	}
	for (l = resolves; l != NULL; l = l->next)
		((GnomeVFSLocalResolve *) l->data)->resolver = NULL;

	/* This also frees the browsers and resolvers. */
	avahi_client_free (client);
	client = NULL;
}

static void
client_event (AvahiClient *changed_client, AvahiClientState state, void *data)
{
	/* The first event comes before avahi_client_new returns. */
	client = changed_client;

	if (state == AVAHI_CLIENT_S_RUNNING || state == AVAHI_CLIENT_S_REGISTERING ||
	    state == AVAHI_CLIENT_S_COLLISION) {
		g_list_foreach (browses, (GFunc) G_CALLBACK (start_browser), NULL);
		g_list_foreach (resolves, (GFunc) G_CALLBACK (start_resolver), NULL);
	} else if (state == AVAHI_CLIENT_FAILURE && !is_connecting) {
		gboolean has_stopped = avahi_client_errno (client) == AVAHI_ERR_DISCONNECTED;

		forget_client ();
		/* Wait for the service to come back. */
		if (has_stopped)
			connect_client ();
	}
}

/* Starts what isn't started yet, now or when the service is there. */
static void
connect_client (void)
{
	static AvahiGLibPoll *poll = NULL;

	if (client != NULL) {
		client_event (client, avahi_client_get_state (client), NULL);
		return;
	}

	if (poll == NULL)
		poll = avahi_glib_poll_new (NULL, G_PRIORITY_DEFAULT);

	/* The client can't be freed while it is being made. */
	is_connecting = TRUE;
	client = avahi_client_new (avahi_glib_poll_get (poll), AVAHI_CLIENT_NO_FAIL, client_event, NULL, NULL);
	is_connecting = FALSE;
	if (client != NULL && avahi_client_get_state (client) == AVAHI_CLIENT_FAILURE)
		forget_client ();
}

/************************* blocking calls ***********************************/

/* These have a client of their own, so any thread can make them. */

typedef struct {
	AvahiSimplePoll *poll;
	AvahiClient *client;
	gint64 end;
} SyncClient;

static void
sync_client_event (AvahiClient *changed_client, AvahiClientState state, void *data)
{
	if (state == AVAHI_CLIENT_FAILURE)
		avahi_simple_poll_quit (data);
}

static gboolean
sync_client_start (SyncClient *sync, int timeout_msec)
{
	sync->end = g_get_monotonic_time () + timeout_msec * G_GINT64_CONSTANT (1000);
	sync->poll = avahi_simple_poll_new ();
	if (sync->poll == NULL)
		return FALSE;

	sync->client = avahi_client_new (avahi_simple_poll_get (sync->poll), 0, sync_client_event, sync->poll, NULL);
	if (sync->client == NULL) {
		avahi_simple_poll_free (sync->poll);
		return FALSE;
	}
	return TRUE;
}

/* Returns when the time is over or an event quits the poll. */
static void
sync_client_run (SyncClient *sync)
{
	gint64 left;

	while ((left = sync->end - g_get_monotonic_time ()) > 0)
		if (avahi_simple_poll_iterate (sync->poll, (int) (left / 1000) + 1) != 0)
			return;
}

static void
sync_client_stop (SyncClient *sync)
{
	avahi_client_free (sync->client);
	avahi_simple_poll_free (sync->poll);
}

typedef struct {
	SyncClient sync;
	int n_unfinished;
} SyncBrowse;

typedef struct {
	SyncBrowse *browse;
	GHashTable *found;
} SyncBrowseType;

static void
sync_browser_event (AvahiServiceBrowser *browser, AvahiIfIndex interface, AvahiProtocol protocol,
		    AvahiBrowserEvent event, const char *name, const char *type, const char *domain,
		    AvahiLookupResultFlags flags, void *data)
{
	SyncBrowseType *browse_type = data;

	if (event == AVAHI_BROWSER_NEW || event == AVAHI_BROWSER_REMOVE) {
		count_service (browse_type->found, name, event == AVAHI_BROWSER_NEW);
	} else if (event == AVAHI_BROWSER_ALL_FOR_NOW || event == AVAHI_BROWSER_FAILURE) {
		if (--browse_type->browse->n_unfinished == 0)
			avahi_simple_poll_quit (browse_type->browse->sync.poll);
	}
}

GnomeVFSResult
_gnome_vfs_dns_sd_local_browse_sync (const char *const *types, int n_types, int timeout_msec,
				     int *n_services, GnomeVFSDNSSDService **services)
{
	SyncBrowse browse = { .n_unfinished = n_types };
	SyncBrowseType *browse_types;
	GnomeVFSDNSSDService service;
	GHashTableIter iter;
	GArray *array;
	gpointer name;
	int i;

	*n_services = 0;
	*services = NULL;
	if (!sync_client_start (&browse.sync, timeout_msec))
		return GNOME_VFS_ERROR_GENERIC;

	browse_types = g_new (SyncBrowseType, n_types);
	for (i = 0; i < n_types; i++) {
		browse_types[i].browse = &browse;
		browse_types[i].found = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
		if (avahi_service_browser_new (browse.sync.client, AVAHI_IF_UNSPEC, AVAHI_PROTO_UNSPEC, types[i],
					       "local", 0, sync_browser_event, &browse_types[i]) == NULL)
			browse.n_unfinished--;
	}
	if (browse.n_unfinished > 0)
		sync_client_run (&browse.sync);
	sync_client_stop (&browse.sync);

	array = g_array_new (FALSE, FALSE, sizeof (GnomeVFSDNSSDService));
	for (i = 0; i < n_types; i++) {
		g_hash_table_iter_init (&iter, browse_types[i].found);
		while (g_hash_table_iter_next (&iter, &name, NULL)) {
			service.name = g_strdup (name);
			service.type = g_strdup (types[i]);
			service.domain = g_strdup ("local");
			g_array_append_val (array, service);
		}
		g_hash_table_destroy (browse_types[i].found);
	}
	g_free (browse_types);

	*n_services = array->len;
	*services = (GnomeVFSDNSSDService *) g_array_free (array, FALSE);
	return GNOME_VFS_OK;
}

typedef struct {
	SyncClient sync;
	gboolean is_found;
	char *host;
	int port;
	char *text;
	int text_len;
} SyncResolve;

static void
sync_resolver_event (AvahiServiceResolver *resolver, AvahiIfIndex interface, AvahiProtocol protocol,
		     AvahiResolverEvent event, const char *name, const char *type, const char *domain,
		     const char *host_name, const AvahiAddress *address, uint16_t port,
		     AvahiStringList *list, AvahiLookupResultFlags flags, void *data)
{
	SyncResolve *resolve = data;

	if (event == AVAHI_RESOLVER_FOUND && !resolve->is_found) {
		resolve->is_found = TRUE;
		resolve->port = port;
		copy_address (address, &resolve->host);
		resolve->text = copy_text (list, &resolve->text_len);
	}
	avahi_simple_poll_quit (resolve->sync.poll);
}

GnomeVFSResult
_gnome_vfs_dns_sd_local_resolve_sync (const char *name, const char *type, int timeout_msec,
				      char **host, int *port, char **text, int *text_len)
{
	SyncResolve resolve = { .is_found = FALSE };

	if (!sync_client_start (&resolve.sync, timeout_msec))
		return GNOME_VFS_ERROR_GENERIC;

	if (avahi_service_resolver_new (resolve.sync.client, AVAHI_IF_UNSPEC, AVAHI_PROTO_UNSPEC, name, type, "local",
					AVAHI_PROTO_INET, 0, sync_resolver_event, &resolve) != NULL)
		sync_client_run (&resolve.sync);
	sync_client_stop (&resolve.sync);

	if (!resolve.is_found)
		return GNOME_VFS_ERROR_HOST_NOT_FOUND;
	*host = resolve.host;
	*port = resolve.port;
	*text = resolve.text;
	*text_len = resolve.text_len;
	return GNOME_VFS_OK;
}

#else /* HAVE_AVAHI */

GnomeVFSLocalBrowse *
_gnome_vfs_dns_sd_local_browse (const char *type, GnomeVFSLocalBrowseCallback callback,
				gpointer data, GDestroyNotify destroy_data)
{
	return NULL;
}

void
_gnome_vfs_dns_sd_local_stop_browse (GnomeVFSLocalBrowse *browse)
{
}

GnomeVFSLocalResolve *
_gnome_vfs_dns_sd_local_resolve (const char *name, const char *type, int timeout_msec,
				 GnomeVFSLocalResolveCallback callback,
				 gpointer data, GDestroyNotify destroy_data)
{
	return NULL;
}

void
_gnome_vfs_dns_sd_local_cancel_resolve (GnomeVFSLocalResolve *resolve)
{
}

GnomeVFSResult
_gnome_vfs_dns_sd_local_browse_sync (const char *const *types, int n_types, int timeout_msec,
				     int *n_services, GnomeVFSDNSSDService **services)
{
	*n_services = 0;
	*services = NULL;
	return GNOME_VFS_ERROR_NOT_SUPPORTED;
}

GnomeVFSResult
_gnome_vfs_dns_sd_local_resolve_sync (const char *name, const char *type, int timeout_msec,
				      char **host, int *port, char **text, int *text_len)
{
	return GNOME_VFS_ERROR_NOT_SUPPORTED;
}

#endif /* HAVE_AVAHI */
