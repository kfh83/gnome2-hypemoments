#include <config.h>

#include "dial-up.h"

#define NM_NAME "org.freedesktop.NetworkManager"
#define NM_PATH "/org/freedesktop/NetworkManager"
#define NM_ACTIVE NM_NAME ".Connection.Active"
#define NM_PROFILE NM_NAME ".Settings.Connection"

/* Values of NMActiveConnectionState */
enum {
	NM_ACTIVATING = 1,
	NM_ACTIVATED = 2
};

struct _DialUp {
	GObject parent;

	GCancellable *cancellable;
	GDBusObjectManager *manager;

	DialUpState state;
	char *profile; /* object path of the configured connection */
	char *uuid;
	char *active; /* object path of the running connection */
	gint64 connected_at; /* monotonic time, or 0 when unknown */
	gboolean looked; /* the state was read at least once */
};

enum {
	CHANGED,
	FAILED,
	NUM_SIGNALS
};

static guint signals[NUM_SIGNALS];

/* The UUID of a profile that this applet handles, kept with the profile's object */
static G_DEFINE_QUARK (dial-up-uuid, profile_uuid)

G_DEFINE_TYPE (DialUp, dial_up, G_TYPE_OBJECT)

static gboolean
is_dial_up (const char *type)
{
	static const char *const types[] = { "gsm", "cdma", "pppoe", NULL };

	return g_strv_contains (types, type);
}

static char *
get_text (GDBusInterface *interface, const char *name)
{
	g_autoptr (GVariant) value = g_dbus_proxy_get_cached_property (G_DBUS_PROXY (interface), name);

	return value ? g_variant_dup_string (value, NULL) : g_strdup ("");
}

/* Looks through NetworkManager's objects for the running connection, or else for a configured one. */
static void
look (DialUp *dial_up)
{
	g_autolist (GDBusObject) objects = g_dbus_object_manager_get_objects (dial_up->manager);
	g_autofree char *profile = NULL, *uuid = NULL, *active = NULL;
	DialUpState state = DIAL_UP_MISSING;

	for (GList *item = objects; item; item = item->next) {
		GDBusObject *object = item->data;
		const char *path = g_dbus_object_get_object_path (object);
		const char *profile_uuid = g_object_get_qdata (item->data, profile_uuid_quark ());
		g_autoptr (GDBusInterface) connection = g_dbus_object_get_interface (object, NM_ACTIVE);

		if (connection) {
			g_autofree char *type = get_text (connection, "Type");
			g_autoptr (GVariant) value = g_dbus_proxy_get_cached_property (G_DBUS_PROXY (connection), "State");
			const guint32 connection_state = value ? g_variant_get_uint32 (value) : 0;

			if (is_dial_up (type) && (connection_state == NM_ACTIVATING || connection_state == NM_ACTIVATED)) {
				state = connection_state == NM_ACTIVATED ? DIAL_UP_CONNECTED : DIAL_UP_CONNECTING;
				g_free (active);
				active = g_strdup (path);
				g_free (profile);
				profile = get_text (connection, "Connection");
				g_free (uuid);
				uuid = get_text (connection, "Uuid");
			}
		} else if (profile_uuid && !active && (!profile || strcmp (path, profile) < 0)) {
			state = DIAL_UP_DISCONNECTED;
			g_free (profile);
			profile = g_strdup (path);
			g_free (uuid);
			uuid = g_strdup (profile_uuid);
		}
	}

	if (state != DIAL_UP_CONNECTED)
		dial_up->connected_at = 0;
	else if (dial_up->state != DIAL_UP_CONNECTED && dial_up->looked)
		dial_up->connected_at = g_get_monotonic_time ();

	g_free (dial_up->profile);
	dial_up->profile = g_steal_pointer (&profile);
	g_free (dial_up->uuid);
	dial_up->uuid = g_steal_pointer (&uuid);
	g_free (dial_up->active);
	dial_up->active = g_steal_pointer (&active);

	dial_up->looked = TRUE;
	dial_up->state = state;
	g_signal_emit (dial_up, signals[CHANGED], 0);
}

typedef struct {
	DialUp *dial_up;
	GDBusObject *object;
} ProfileCall;

static void
profile_received (GObject *source, GAsyncResult *result, gpointer data)
{
	ProfileCall *call = data;
	g_autoptr (GError) error = NULL;
	g_autoptr (GVariant) reply = g_dbus_proxy_call_finish (G_DBUS_PROXY (source), result, &error);

	if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED)) {
		const char *type = NULL, *uuid = NULL;

		if (reply) {
			g_autoptr (GVariant) settings = g_variant_get_child_value (reply, 0);
			g_autoptr (GVariant) common = g_variant_lookup_value (settings, "connection", G_VARIANT_TYPE_VARDICT);

			if (common) {
				g_variant_lookup (common, "type", "&s", &type);
				g_variant_lookup (common, "uuid", "&s", &uuid);
			}
			g_object_set_qdata_full (G_OBJECT (call->object), profile_uuid_quark (),
			                         type && uuid && is_dial_up (type) ? g_strdup (uuid) : NULL, g_free);
		}
		look (call->dial_up);
	}

	g_object_unref (call->object);
	g_free (call);
}

static void
read_profile (DialUp *dial_up, GDBusObject *object, GDBusInterface *profile)
{
	ProfileCall *call = g_new (ProfileCall, 1);

	call->dial_up = dial_up;
	call->object = g_object_ref (object);
	g_dbus_proxy_call (G_DBUS_PROXY (profile), "GetSettings", NULL, G_DBUS_CALL_FLAGS_NONE, -1, dial_up->cancellable,
	                   profile_received, call);
}

static void
object_added (GDBusObjectManager *manager, GDBusObject *object, DialUp *dial_up)
{
	g_autoptr (GDBusInterface) profile = g_dbus_object_get_interface (object, NM_PROFILE);

	if (profile)
		read_profile (dial_up, object, profile);
	else
		look (dial_up);
}

static void
object_removed (GDBusObjectManager *manager, GDBusObject *object, DialUp *dial_up)
{
	look (dial_up);
}

static void
properties_changed (GDBusObjectManagerClient *manager, GDBusObjectProxy *object, GDBusProxy *interface,
                    GVariant *changed, const char *const *invalidated, DialUp *dial_up)
{
	if (g_str_equal (g_dbus_proxy_get_interface_name (interface), NM_ACTIVE))
		look (dial_up);
}

static void
signal_received (GDBusObjectManagerClient *manager, GDBusObjectProxy *object, GDBusProxy *interface,
                 const char *sender, const char *signal, GVariant *arguments, DialUp *dial_up)
{
	if (g_str_equal (g_dbus_proxy_get_interface_name (interface), NM_PROFILE) && g_str_equal (signal, "Updated"))
		read_profile (dial_up, G_DBUS_OBJECT (object), G_DBUS_INTERFACE (interface));
}

static void
manager_ready (GObject *source, GAsyncResult *result, gpointer data)
{
	DialUp *dial_up = data;
	g_autoptr (GError) error = NULL;
	GDBusObjectManager *manager = g_dbus_object_manager_client_new_for_bus_finish (result, &error);

	if (!manager) {
		if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
			g_warning ("[!] Could not reach NetworkManager: %s", error->message);
		return;
	}

	dial_up->manager = manager;
	g_signal_connect_object (manager, "object-added", G_CALLBACK (object_added), dial_up, 0);
	g_signal_connect_object (manager, "object-removed", G_CALLBACK (object_removed), dial_up, 0);
	g_signal_connect_object (manager, "interface-proxy-properties-changed", G_CALLBACK (properties_changed), dial_up, 0);
	g_signal_connect_object (manager, "interface-proxy-signal", G_CALLBACK (signal_received), dial_up, 0);

	look (dial_up);

	{
		g_autolist (GDBusObject) objects = g_dbus_object_manager_get_objects (manager);

		for (GList *item = objects; item; item = item->next) {
			g_autoptr (GDBusInterface) profile = g_dbus_object_get_interface (item->data, NM_PROFILE);

			if (profile)
				read_profile (dial_up, item->data, profile);
		}
	}
}

static void
dial_up_init (DialUp *dial_up)
{
	dial_up->cancellable = g_cancellable_new ();
	g_dbus_object_manager_client_new_for_bus (G_BUS_TYPE_SYSTEM, G_DBUS_OBJECT_MANAGER_CLIENT_FLAGS_DO_NOT_AUTO_START,
	                                          NM_NAME, "/org/freedesktop", NULL, NULL, NULL,
	                                          dial_up->cancellable, manager_ready, dial_up);
}

static void
dial_up_finalize (GObject *object)
{
	DialUp *dial_up = DIAL_UP (object);

	g_cancellable_cancel (dial_up->cancellable);
	g_object_unref (dial_up->cancellable);
	g_clear_object (&dial_up->manager);
	g_free (dial_up->profile);
	g_free (dial_up->uuid);
	g_free (dial_up->active);
	G_OBJECT_CLASS (dial_up_parent_class)->finalize (object);
}

static void
dial_up_class_init (DialUpClass *klass)
{
	G_OBJECT_CLASS (klass)->finalize = dial_up_finalize;
	signals[CHANGED] = g_signal_new ("changed", TYPE_DIAL_UP, G_SIGNAL_RUN_LAST, 0, NULL, NULL, NULL, G_TYPE_NONE, 0);
	signals[FAILED] = g_signal_new ("failed", TYPE_DIAL_UP, G_SIGNAL_RUN_LAST, 0, NULL, NULL, NULL, G_TYPE_NONE,
	                                1, G_TYPE_STRING);
}

DialUp *
dial_up_new (void)
{
	return g_object_new (TYPE_DIAL_UP, NULL);
}

DialUpState
dial_up_get_state (DialUp *dial_up)
{
	return dial_up->state;
}

gint64
dial_up_get_seconds (DialUp *dial_up)
{
	return dial_up->connected_at ? (g_get_monotonic_time () - dial_up->connected_at) / G_USEC_PER_SEC : -1;
}

char *
dial_up_get_uuid (DialUp *dial_up)
{
	return g_strdup (dial_up->uuid);
}

static void
request_answered (GObject *source, GAsyncResult *result, gpointer data)
{
	DialUp *dial_up = data;
	g_autoptr (GError) error = NULL;
	g_autoptr (GVariant) reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), result, &error);

	if (!reply && !g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED)) {
		g_dbus_error_strip_remote_error (error);
		g_signal_emit (dial_up, signals[FAILED], 0, error->message);
	}
}

static void
request (DialUp *dial_up, const char *method, GVariant *arguments)
{
	GDBusConnection *bus = g_dbus_object_manager_client_get_connection (G_DBUS_OBJECT_MANAGER_CLIENT (dial_up->manager));

	/* There is no time limit, because the user may be asked for a password. */
	g_dbus_connection_call (bus, NM_NAME, NM_PATH, NM_NAME, method, arguments, NULL,
	                        G_DBUS_CALL_FLAGS_ALLOW_INTERACTIVE_AUTHORIZATION, G_MAXINT, dial_up->cancellable,
	                        request_answered, dial_up);
}

void
dial_up_connect (DialUp *dial_up)
{
	if (dial_up->state == DIAL_UP_DISCONNECTED)
		request (dial_up, "ActivateConnection", g_variant_new ("(ooo)", dial_up->profile, "/", "/"));
}

void
dial_up_disconnect (DialUp *dial_up)
{
	if (dial_up->active)
		request (dial_up, "DeactivateConnection", g_variant_new ("(o)", dial_up->active));
}
