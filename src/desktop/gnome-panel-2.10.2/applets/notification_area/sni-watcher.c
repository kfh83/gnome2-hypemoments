/* sni-watcher.c
 *
 * Built-in StatusNotifierWatcher implementation for both
 * org.kde.StatusNotifierWatcher and org.freedesktop.StatusNotifierWatcher.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <config.h>
#include <string.h>

#include "sni-watcher.h"

#define WATCHER_OBJECT_PATH "/StatusNotifierWatcher"
#define KDE_WATCHER_IFACE   "org.kde.StatusNotifierWatcher"
#define FDO_WATCHER_IFACE   "org.freedesktop.StatusNotifierWatcher"

static const gchar watcher_introspection_xml[] =
  "<node>"
  "  <interface name='org.kde.StatusNotifierWatcher'>"
  "    <method name='RegisterStatusNotifierItem'>"
  "      <arg name='service' type='s' direction='in'/>"
  "    </method>"
  "    <method name='RegisterStatusNotifierHost'>"
  "      <arg name='service' type='s' direction='in'/>"
  "    </method>"
  "    <property name='RegisteredStatusNotifierItems' type='as' access='read'/>"
  "    <property name='IsStatusNotifierHostRegistered' type='b' access='read'/>"
  "    <property name='ProtocolVersion' type='i' access='read'/>"
  "    <signal name='StatusNotifierItemRegistered'>"
  "      <arg name='service' type='s'/>"
  "    </signal>"
  "    <signal name='StatusNotifierItemUnregistered'>"
  "      <arg name='service' type='s'/>"
  "    </signal>"
  "    <signal name='StatusNotifierHostRegistered'/>"
  "    <signal name='StatusNotifierHostUnregistered'/>"
  "  </interface>"
  "  <interface name='org.freedesktop.StatusNotifierWatcher'>"
  "    <method name='RegisterStatusNotifierItem'>"
  "      <arg name='service' type='s' direction='in'/>"
  "    </method>"
  "    <method name='RegisterStatusNotifierHost'>"
  "      <arg name='service' type='s' direction='in'/>"
  "    </method>"
  "    <property name='RegisteredStatusNotifierItems' type='as' access='read'/>"
  "    <property name='IsStatusNotifierHostRegistered' type='b' access='read'/>"
  "    <property name='ProtocolVersion' type='i' access='read'/>"
  "    <signal name='StatusNotifierItemRegistered'>"
  "      <arg name='service' type='s'/>"
  "    </signal>"
  "    <signal name='StatusNotifierItemUnregistered'>"
  "      <arg name='service' type='s'/>"
  "    </signal>"
  "    <signal name='StatusNotifierHostRegistered'/>"
  "    <signal name='StatusNotifierHostUnregistered'/>"
  "  </interface>"
  "</node>";

typedef struct
{
  SniWatcher *watcher;
  gchar *key;       /* "bus_name/object/path" */
  gchar *bus_name;
  guint watch_id;
} WatchedEntry;

struct _SniWatcher
{
  GObject parent_instance;

  GDBusConnection *connection;
  GDBusNodeInfo *introspection;
  guint kde_reg_id;
  guint fdo_reg_id;
  guint kde_name_id;
  guint fdo_name_id;

  GHashTable *items; /* key -> WatchedEntry* */
  GHashTable *hosts; /* bus_name -> WatchedEntry* */
};

struct _SniWatcherClass
{
  GObjectClass parent_class;
};

G_DEFINE_TYPE (SniWatcher, sni_watcher, G_TYPE_OBJECT)

static void
watched_entry_free (gpointer data)
{
  WatchedEntry *e = data;
  if (e == NULL)
    return;
  if (e->watch_id != 0)
    g_bus_unwatch_name (e->watch_id);
  g_free (e->key);
  g_free (e->bus_name);
  g_free (e);
}

static void
emit_both_interfaces (SniWatcher  *watcher,
                      const gchar *signal_name,
                      GVariant    *params)
{
  if (watcher->connection == NULL || g_dbus_connection_is_closed (watcher->connection))
    {
      if (params != NULL)
        g_variant_unref (g_variant_ref_sink (params));
      return;
    }

  if (params != NULL)
    g_variant_ref_sink (params);

  g_dbus_connection_emit_signal (watcher->connection, NULL,
                                 WATCHER_OBJECT_PATH,
                                 KDE_WATCHER_IFACE,
                                 signal_name,
                                 params, NULL);
  g_dbus_connection_emit_signal (watcher->connection, NULL,
                                 WATCHER_OBJECT_PATH,
                                 FDO_WATCHER_IFACE,
                                 signal_name,
                                 params, NULL);

  if (params != NULL)
    g_variant_unref (params);
}

static void
item_name_vanished_cb (GDBusConnection *connection,
                       const gchar     *name,
                       gpointer         user_data)
{
  WatchedEntry *e = user_data;
  SniWatcher *watcher = e->watcher;
  gchar *key_copy;

  if (watcher->items == NULL || g_hash_table_lookup (watcher->items, e->key) != e)
    return;

  key_copy = g_strdup (e->key);
  g_hash_table_remove (watcher->items, key_copy);
  emit_both_interfaces (watcher, "StatusNotifierItemUnregistered",
                        g_variant_new ("(s)", key_copy));
  g_free (key_copy);
}

static void
host_name_vanished_cb (GDBusConnection *connection,
                       const gchar     *name,
                       gpointer         user_data)
{
  WatchedEntry *e = user_data;
  SniWatcher *watcher = e->watcher;

  if (watcher->hosts == NULL || g_hash_table_lookup (watcher->hosts, e->key) != e)
    return;

  g_hash_table_remove (watcher->hosts, e->key);
  emit_both_interfaces (watcher, "StatusNotifierHostUnregistered", NULL);
}

static void
register_item (SniWatcher  *watcher,
               const gchar *sender,
               const gchar *service)
{
  gchar *bus_name = NULL;
  gchar *object_path = NULL;
  gchar *key;
  WatchedEntry *e;

  if (service == NULL || service[0] == '\0')
    return;

  if (service[0] == '/')
    {
      /* Ayatana/AppIndicator passes object path only; sender is the bus name. */
      if (sender == NULL || sender[0] == '\0')
        return;
      bus_name = g_strdup (sender);
      object_path = g_strdup (service);
    }
  else
    {
      const gchar *slash = strchr (service, '/');
      if (slash != NULL)
        {
          bus_name = g_strndup (service, (gsize) (slash - service));
          object_path = g_strdup (slash);
        }
      else
        {
          bus_name = g_strdup (service);
          object_path = g_strdup ("/StatusNotifierItem");
        }
    }

  key = g_strconcat (bus_name, object_path, NULL);
  g_free (object_path);

  if (g_hash_table_contains (watcher->items, key))
    {
      g_free (bus_name);
      g_free (key);
      return;
    }

  e = g_new0 (WatchedEntry, 1);
  e->watcher = watcher;
  e->key = key;
  e->bus_name = bus_name;
  e->watch_id = g_bus_watch_name_on_connection (watcher->connection,
                                                e->bus_name,
                                                G_BUS_NAME_WATCHER_FLAGS_NONE,
                                                NULL,
                                                item_name_vanished_cb,
                                                e, NULL);
  g_hash_table_insert (watcher->items, e->key, e);

  emit_both_interfaces (watcher, "StatusNotifierItemRegistered",
                        g_variant_new ("(s)", e->key));
}

static void
register_host (SniWatcher  *watcher,
               const gchar *sender,
               const gchar *service)
{
  const gchar *name = (service != NULL && service[0] != '\0') ? service : sender;
  WatchedEntry *e;

  if (name == NULL || name[0] == '\0')
    return;

  if (g_hash_table_contains (watcher->hosts, name))
    return;

  e = g_new0 (WatchedEntry, 1);
  e->watcher = watcher;
  e->key = g_strdup (name);
  e->bus_name = g_strdup (name);
  e->watch_id = g_bus_watch_name_on_connection (watcher->connection,
                                                e->bus_name,
                                                G_BUS_NAME_WATCHER_FLAGS_NONE,
                                                NULL,
                                                host_name_vanished_cb,
                                                e, NULL);
  g_hash_table_insert (watcher->hosts, e->key, e);

  emit_both_interfaces (watcher, "StatusNotifierHostRegistered", NULL);
}

static void
watcher_method_call (GDBusConnection       *connection,
                     const gchar           *sender,
                     const gchar           *object_path,
                     const gchar           *interface_name,
                     const gchar           *method_name,
                     GVariant              *parameters,
                     GDBusMethodInvocation *invocation,
                     gpointer               user_data)
{
  SniWatcher *watcher = SNI_WATCHER (user_data);

  if (g_strcmp0 (method_name, "RegisterStatusNotifierItem") == 0)
    {
      const gchar *service = NULL;
      g_variant_get (parameters, "(&s)", &service);
      register_item (watcher, sender, service);
      g_dbus_method_invocation_return_value (invocation, NULL);
    }
  else if (g_strcmp0 (method_name, "RegisterStatusNotifierHost") == 0)
    {
      const gchar *service = NULL;
      g_variant_get (parameters, "(&s)", &service);
      register_host (watcher, sender, service);
      g_dbus_method_invocation_return_value (invocation, NULL);
    }
  else
    {
      g_dbus_method_invocation_return_error (invocation,
                                             G_DBUS_ERROR,
                                             G_DBUS_ERROR_UNKNOWN_METHOD,
                                             "Unknown method %s", method_name);
    }
}

static GVariant *
watcher_get_property (GDBusConnection  *connection,
                      const gchar      *sender,
                      const gchar      *object_path,
                      const gchar      *interface_name,
                      const gchar      *property_name,
                      GError          **error,
                      gpointer          user_data)
{
  SniWatcher *watcher = SNI_WATCHER (user_data);

  if (g_strcmp0 (property_name, "RegisteredStatusNotifierItems") == 0)
    {
      GVariantBuilder b;
      GHashTableIter iter;
      gpointer key;

      g_variant_builder_init (&b, G_VARIANT_TYPE ("as"));
      g_hash_table_iter_init (&iter, watcher->items);
      while (g_hash_table_iter_next (&iter, &key, NULL))
        g_variant_builder_add (&b, "s", (const gchar *) key);
      return g_variant_builder_end (&b);
    }
  if (g_strcmp0 (property_name, "IsStatusNotifierHostRegistered") == 0)
    {
      /* Always report TRUE while this tray applet owns the watcher. */
      return g_variant_new_boolean (TRUE);
    }
  if (g_strcmp0 (property_name, "ProtocolVersion") == 0)
    {
      return g_variant_new_int32 (0);
    }

  g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_PROPERTY,
               "Unknown property %s", property_name);
  return NULL;
}

static const GDBusInterfaceVTable watcher_vtable = {
  watcher_method_call,
  watcher_get_property,
  NULL,
  { 0 }
};

static void
sni_watcher_dispose (GObject *object)
{
  SniWatcher *watcher = SNI_WATCHER (object);

  if (watcher->kde_name_id != 0)
    {
      g_bus_unown_name (watcher->kde_name_id);
      watcher->kde_name_id = 0;
    }
  if (watcher->fdo_name_id != 0)
    {
      g_bus_unown_name (watcher->fdo_name_id);
      watcher->fdo_name_id = 0;
    }
  if (watcher->connection != NULL)
    {
      if (watcher->kde_reg_id != 0)
        {
          g_dbus_connection_unregister_object (watcher->connection, watcher->kde_reg_id);
          watcher->kde_reg_id = 0;
        }
      if (watcher->fdo_reg_id != 0)
        {
          g_dbus_connection_unregister_object (watcher->connection, watcher->fdo_reg_id);
          watcher->fdo_reg_id = 0;
        }
      g_object_unref (watcher->connection);
      watcher->connection = NULL;
    }
  if (watcher->items != NULL)
    {
      g_hash_table_destroy (watcher->items);
      watcher->items = NULL;
    }
  if (watcher->hosts != NULL)
    {
      g_hash_table_destroy (watcher->hosts);
      watcher->hosts = NULL;
    }
  if (watcher->introspection != NULL)
    {
      g_dbus_node_info_unref (watcher->introspection);
      watcher->introspection = NULL;
    }

  G_OBJECT_CLASS (sni_watcher_parent_class)->dispose (object);
}

static void
sni_watcher_class_init (SniWatcherClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->dispose = sni_watcher_dispose;
}

static void
sni_watcher_init (SniWatcher *watcher)
{
  watcher->items = g_hash_table_new_full (g_str_hash, g_str_equal,
                                          NULL, watched_entry_free);
  watcher->hosts = g_hash_table_new_full (g_str_hash, g_str_equal,
                                          NULL, watched_entry_free);
}

SniWatcher *
sni_watcher_new (GDBusConnection *connection)
{
  SniWatcher *watcher;

  g_return_val_if_fail (G_IS_DBUS_CONNECTION (connection), NULL);

  watcher = g_object_new (SNI_TYPE_WATCHER, NULL);
  watcher->connection = g_object_ref (connection);
  watcher->introspection = g_dbus_node_info_new_for_xml (watcher_introspection_xml, NULL);

  if (watcher->introspection != NULL)
    {
      watcher->kde_reg_id = g_dbus_connection_register_object (
          connection, WATCHER_OBJECT_PATH,
          watcher->introspection->interfaces[0],
          &watcher_vtable, watcher, NULL, NULL);
      watcher->fdo_reg_id = g_dbus_connection_register_object (
          connection, WATCHER_OBJECT_PATH,
          watcher->introspection->interfaces[1],
          &watcher_vtable, watcher, NULL, NULL);
    }

  watcher->kde_name_id = g_bus_own_name_on_connection (
      connection, KDE_WATCHER_IFACE,
      G_BUS_NAME_OWNER_FLAGS_NONE,
      NULL, NULL, NULL, NULL);
  watcher->fdo_name_id = g_bus_own_name_on_connection (
      connection, FDO_WATCHER_IFACE,
      G_BUS_NAME_OWNER_FLAGS_NONE,
      NULL, NULL, NULL, NULL);

  return watcher;
}
