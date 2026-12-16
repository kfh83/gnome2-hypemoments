/* Unit and integration tests for StatusNotifierWatcher, StatusNotifierItem,
 * and com.canonical.dbusmenu in the Notification Area applet.
 * Runs against an isolated private GTestDBus session bus. */

#include <config.h>
#include <string.h>
#include <gio/gio.h>
#include <gtk/gtk.h>

#include "sni-manager.h"
#include "sni-dbusmenu.h"

static const gchar mock_item_xml[] =
  "<node>"
  "  <interface name='org.kde.StatusNotifierItem'>"
  "    <property name='Id' type='s' access='read'/>"
  "    <property name='Title' type='s' access='read'/>"
  "    <property name='Status' type='s' access='read'/>"
  "    <property name='IconName' type='s' access='read'/>"
  "    <property name='IconPixmap' type='a(iiay)' access='read'/>"
  "    <property name='Menu' type='o' access='read'/>"
  "    <property name='ItemIsMenu' type='b' access='read'/>"
  "    <property name='ToolTip' type='(sa(iiay)ss)' access='read'/>"
  "    <method name='Activate'>"
  "      <arg name='x' type='i' direction='in'/>"
  "      <arg name='y' type='i' direction='in'/>"
  "    </method>"
  "    <method name='SecondaryActivate'>"
  "      <arg name='x' type='i' direction='in'/>"
  "      <arg name='y' type='i' direction='in'/>"
  "    </method>"
  "    <method name='Scroll'>"
  "      <arg name='delta' type='i' direction='in'/>"
  "      <arg name='orientation' type='s' direction='in'/>"
  "    </method>"
  "    <signal name='NewStatus'>"
  "      <arg name='status' type='s'/>"
  "    </signal>"
  "    <signal name='NewToolTip'/>"
  "  </interface>"
  "</node>";

static const gchar mock_menu_xml[] =
  "<node>"
  "  <interface name='com.canonical.dbusmenu'>"
  "    <method name='AboutToShow'>"
  "      <arg name='id' type='i' direction='in'/>"
  "      <arg name='needUpdate' type='b' direction='out'/>"
  "    </method>"
  "    <method name='GetLayout'>"
  "      <arg name='parentId' type='i' direction='in'/>"
  "      <arg name='recursionDepth' type='i' direction='in'/>"
  "      <arg name='propertyNames' type='as' direction='in'/>"
  "      <arg name='revision' type='u' direction='out'/>"
  "      <arg name='layout' type='(ia{sv}av)' direction='out'/>"
  "    </method>"
  "    <method name='Event'>"
  "      <arg name='id' type='i' direction='in'/>"
  "      <arg name='eventId' type='s' direction='in'/>"
  "      <arg name='data' type='v' direction='in'/>"
  "      <arg name='timestamp' type='u' direction='in'/>"
  "    </method>"
  "  </interface>"
  "</node>";

typedef struct
{
  gchar *status;
  gchar *tooltip_title;
  gint activate_calls;
  gint secondary_calls;
  gint scroll_calls;
  gint scroll_last_delta;
  gint about_to_show_calls;
  gint clicked_item_id;
} MockState;

static gboolean
wait_until (gboolean (*predicate) (gpointer), gpointer data, guint timeout_ms)
{
  gint64 deadline = g_get_monotonic_time () + (gint64) timeout_ms * 1000;
  while (g_get_monotonic_time () < deadline)
    {
      if (predicate (data))
        return TRUE;
      while (gtk_events_pending ())
        gtk_main_iteration_do (FALSE);
      g_main_context_iteration (NULL, FALSE);
      g_usleep (5000);
    }
  return predicate (data);
}

static void
mock_item_method_call (GDBusConnection       *connection,
                       const gchar           *sender,
                       const gchar           *object_path,
                       const gchar           *interface_name,
                       const gchar           *method_name,
                       GVariant              *parameters,
                       GDBusMethodInvocation *invocation,
                       gpointer               user_data)
{
  MockState *st = user_data;

  if (g_strcmp0 (method_name, "Activate") == 0)
    st->activate_calls++;
  else if (g_strcmp0 (method_name, "SecondaryActivate") == 0)
    st->secondary_calls++;
  else if (g_strcmp0 (method_name, "Scroll") == 0)
    {
      gint32 delta = 0;
      const gchar *orient = NULL;
      g_variant_get (parameters, "(i&s)", &delta, &orient);
      st->scroll_calls++;
      st->scroll_last_delta = delta;
    }
  g_dbus_method_invocation_return_value (invocation, NULL);
}

static GVariant *
make_solid_argb_pixmap (gint w, gint h, guchar a, guchar r, guchar g, guchar b)
{
  GVariantBuilder outer;
  gsize nbytes = (gsize) w * (gsize) h * 4;
  guchar *buf = g_malloc (nbytes);
  gsize i;

  for (i = 0; i < nbytes; i += 4)
    {
      buf[i + 0] = a;
      buf[i + 1] = r;
      buf[i + 2] = g;
      buf[i + 3] = b;
    }

  g_variant_builder_init (&outer, G_VARIANT_TYPE ("a(iiay)"));
  g_variant_builder_add (&outer, "(ii@ay)", w, h,
                         g_variant_new_from_data (G_VARIANT_TYPE ("ay"),
                                                  buf, nbytes, TRUE,
                                                  g_free, buf));
  return g_variant_builder_end (&outer);
}

static GVariant *
mock_item_get_property (GDBusConnection  *connection,
                        const gchar      *sender,
                        const gchar      *object_path,
                        const gchar      *interface_name,
                        const gchar      *property_name,
                        GError          **error,
                        gpointer          user_data)
{
  MockState *st = user_data;

  if (g_strcmp0 (property_name, "Id") == 0)
    return g_variant_new_string ("mock-app");
  if (g_strcmp0 (property_name, "Title") == 0)
    return g_variant_new_string ("Mock App");
  if (g_strcmp0 (property_name, "Status") == 0)
    return g_variant_new_string (st->status);
  if (g_strcmp0 (property_name, "IconName") == 0)
    return g_variant_new_string ("");
  if (g_strcmp0 (property_name, "IconPixmap") == 0)
    return make_solid_argb_pixmap (22, 22, 0xff, 0x12, 0x88, 0xee);
  if (g_strcmp0 (property_name, "Menu") == 0)
    return g_variant_new_object_path ("/MenuBar");
  if (g_strcmp0 (property_name, "ItemIsMenu") == 0)
    return g_variant_new_boolean (FALSE);
  if (g_strcmp0 (property_name, "ToolTip") == 0)
    {
      GVariantBuilder empty_pix;
      g_variant_builder_init (&empty_pix, G_VARIANT_TYPE ("a(iiay)"));
      return g_variant_new ("(s@a(iiay)ss)", "", g_variant_builder_end (&empty_pix),
                            st->tooltip_title, "Status body");
    }

  g_set_error (error, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_PROPERTY,
               "Unknown property %s", property_name);
  return NULL;
}

static GVariant *
make_menu_item (gint32 id, GVariant *props, GVariant *children)
{
  return g_variant_new ("(i@a{sv}@av)", id, props, children);
}

static void
mock_menu_method_call (GDBusConnection       *connection,
                       const gchar           *sender,
                       const gchar           *object_path,
                       const gchar           *interface_name,
                       const gchar           *method_name,
                       GVariant              *parameters,
                       GDBusMethodInvocation *invocation,
                       gpointer               user_data)
{
  MockState *st = user_data;

  if (g_strcmp0 (method_name, "AboutToShow") == 0)
    {
      st->about_to_show_calls++;
      g_dbus_method_invocation_return_value (invocation, g_variant_new ("(b)", FALSE));
      return;
    }

  if (g_strcmp0 (method_name, "GetLayout") == 0)
    {
      GVariantBuilder root_props, root_children;
      GVariantBuilder p1, p2, p3, empty_children;

      g_variant_builder_init (&empty_children, G_VARIANT_TYPE ("av"));

      g_variant_builder_init (&p1, G_VARIANT_TYPE ("a{sv}"));
      g_variant_builder_add (&p1, "{sv}", "label", g_variant_new_string ("_Open"));
      g_variant_builder_add (&p1, "{sv}", "enabled", g_variant_new_boolean (TRUE));

      g_variant_builder_init (&p2, G_VARIANT_TYPE ("a{sv}"));
      g_variant_builder_add (&p2, "{sv}", "type", g_variant_new_string ("separator"));

      g_variant_builder_init (&p3, G_VARIANT_TYPE ("a{sv}"));
      g_variant_builder_add (&p3, "{sv}", "label", g_variant_new_string ("_Muted"));
      g_variant_builder_add (&p3, "{sv}", "toggle-type", g_variant_new_string ("checkmark"));
      g_variant_builder_add (&p3, "{sv}", "toggle-state", g_variant_new_int32 (1));

      g_variant_builder_init (&root_props, G_VARIANT_TYPE ("a{sv}"));
      g_variant_builder_init (&root_children, G_VARIANT_TYPE ("av"));
      g_variant_builder_add (&root_children, "v",
                             make_menu_item (10, g_variant_builder_end (&p1),
                                             g_variant_new_array (G_VARIANT_TYPE ("v"), NULL, 0)));
      g_variant_builder_add (&root_children, "v",
                             make_menu_item (11, g_variant_builder_end (&p2),
                                             g_variant_new_array (G_VARIANT_TYPE ("v"), NULL, 0)));
      g_variant_builder_add (&root_children, "v",
                             make_menu_item (12, g_variant_builder_end (&p3),
                                             g_variant_new_array (G_VARIANT_TYPE ("v"), NULL, 0)));

      g_dbus_method_invocation_return_value (
          invocation,
          g_variant_new ("(u@(ia{sv}av))", 1u,
                         make_menu_item (0,
                                         g_variant_builder_end (&root_props),
                                         g_variant_builder_end (&root_children))));
      g_variant_builder_clear (&empty_children);
      return;
    }

  if (g_strcmp0 (method_name, "Event") == 0)
    {
      gint32 id = 0;
      const gchar *ev = NULL;
      GVariant *v = NULL;
      guint32 ts = 0;
      g_variant_get (parameters, "(i&svu)", &id, &ev, &v, &ts);
      if (g_strcmp0 (ev, "clicked") == 0)
        st->clicked_item_id = id;
      if (v != NULL)
        g_variant_unref (v);
      g_dbus_method_invocation_return_value (invocation, NULL);
      return;
    }

  g_dbus_method_invocation_return_error (invocation, G_DBUS_ERROR,
                                         G_DBUS_ERROR_UNKNOWN_METHOD, "Unknown");
}

static const GDBusInterfaceVTable mock_item_vtable = {
  mock_item_method_call, mock_item_get_property, NULL, { 0 }
};

static const GDBusInterfaceVTable mock_menu_vtable = {
  mock_menu_method_call, NULL, NULL, { 0 }
};

typedef struct
{
  GtkWidget *box;
  GtkWidget *icon;
  gint added_count;
  gint removed_count;
  GtkMenu *fetched_menu;
  gboolean menu_ready;
  gboolean watcher_ready;
  gboolean host_registered;
  gboolean item_registered;
} Harness;

static void
on_icon_added (SniManager *mgr, GtkWidget *widget, gpointer user_data)
{
  Harness *h = user_data;
  h->added_count++;
  h->icon = widget;
  gtk_box_pack_end (GTK_BOX (h->box), widget, FALSE, FALSE, 0);
}

static void
on_icon_removed (SniManager *mgr, GtkWidget *widget, gpointer user_data)
{
  Harness *h = user_data;
  h->removed_count++;
  if (h->icon == widget)
    h->icon = NULL;
  if (gtk_widget_get_parent (widget) != NULL)
    gtk_container_remove (GTK_CONTAINER (h->box), widget);
}

static void
on_menu_ready (GtkMenu *menu, gpointer user_data)
{
  Harness *h = user_data;
  h->fetched_menu = menu;
  if (menu != NULL)
    g_object_ref_sink (menu);
  h->menu_ready = TRUE;
}

static gboolean pred_icon_added (gpointer d) { return ((Harness *) d)->added_count == 1; }
static gboolean pred_icon_hidden (gpointer d) { return ((Harness *) d)->icon != NULL && !gtk_widget_get_visible (((Harness *) d)->icon); }
static gboolean pred_icon_shown (gpointer d) { return ((Harness *) d)->icon != NULL && gtk_widget_get_visible (((Harness *) d)->icon); }
static gboolean pred_icon_removed (gpointer d) { return ((Harness *) d)->removed_count == 1; }
static gboolean pred_menu_ready (gpointer d) { return ((Harness *) d)->menu_ready; }
static gboolean pred_watcher_ready (gpointer d) { return ((Harness *) d)->watcher_ready; }
static gboolean pred_item_registered (gpointer d) { return ((Harness *) d)->item_registered; }
static gboolean pred_activate_called (gpointer d) { return ((MockState *) d)->activate_calls == 1; }
static gboolean pred_secondary_called (gpointer d) { return ((MockState *) d)->secondary_calls == 1; }
static gboolean pred_scroll_called (gpointer d) { return ((MockState *) d)->scroll_calls == 1; }
static gboolean pred_menu_clicked (gpointer d) { return ((MockState *) d)->clicked_item_id == 10; }

static void
on_host_reg_prop_cb (GObject *source, GAsyncResult *res, gpointer user_data)
{
  Harness *h = user_data;
  GVariant *reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, NULL);
  if (reply != NULL)
    {
      GVariant *v = NULL;
      g_variant_get (reply, "(v)", &v);
      if (v != NULL)
        {
          h->host_registered = g_variant_get_boolean (v);
          g_variant_unref (v);
        }
      g_variant_unref (reply);
      h->watcher_ready = TRUE;
    }
}

static void
on_watcher_appeared_cb (GDBusConnection *conn,
                        const gchar     *name,
                        const gchar     *owner,
                        gpointer         user_data)
{
  g_dbus_connection_call (conn,
                          "org.kde.StatusNotifierWatcher",
                          "/StatusNotifierWatcher",
                          "org.freedesktop.DBus.Properties",
                          "Get",
                          g_variant_new ("(ss)", "org.kde.StatusNotifierWatcher",
                                         "IsStatusNotifierHostRegistered"),
                          G_VARIANT_TYPE ("(v)"),
                          G_DBUS_CALL_FLAGS_NONE, 2000, NULL,
                          on_host_reg_prop_cb, user_data);
}

static void
on_register_item_cb (GObject *source, GAsyncResult *res, gpointer user_data)
{
  Harness *h = user_data;
  GError *error = NULL;
  GVariant *reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, &error);
  g_assert_no_error (error);
  if (reply != NULL)
    g_variant_unref (reply);
  h->item_registered = TRUE;
}

static void
test_sni_full_lifecycle (void)
{
  GTestDBus *dbus;
  const gchar *addr;
  GDBusConnection *host_conn;
  GDBusConnection *app_conn;
  SniManager *mgr;
  GtkWidget *win;
  Harness h = { 0 };
  MockState st = { 0 };
  GDBusNodeInfo *item_info;
  GDBusNodeInfo *menu_info;
  guint item_reg_id, menu_reg_id, watcher_watch_id;
  GError *error = NULL;

  st.status = g_strdup ("Active");
  st.tooltip_title = g_strdup ("Mock Title");

  dbus = g_test_dbus_new (G_TEST_DBUS_NONE);
  g_test_dbus_up (dbus);
  addr = g_test_dbus_get_bus_address (dbus);

  host_conn = g_dbus_connection_new_for_address_sync (
      addr,
      G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
      G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
      NULL, NULL, &error);
  g_assert_no_error (error);

  app_conn = g_dbus_connection_new_for_address_sync (
      addr,
      G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
      G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
      NULL, NULL, &error);
  g_assert_no_error (error);

  win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
  h.box = gtk_hbox_new (FALSE, 1);
  gtk_container_add (GTK_CONTAINER (win), h.box);
  gtk_widget_show_all (win);

  mgr = sni_manager_new (host_conn);
  g_signal_connect (mgr, "icon-added", G_CALLBACK (on_icon_added), &h);
  g_signal_connect (mgr, "icon-removed", G_CALLBACK (on_icon_removed), &h);

  watcher_watch_id = g_bus_watch_name_on_connection (
      app_conn, "org.kde.StatusNotifierWatcher",
      G_BUS_NAME_WATCHER_FLAGS_NONE,
      on_watcher_appeared_cb, NULL, &h, NULL);
  g_assert_true (wait_until (pred_watcher_ready, &h, 2000));
  g_assert_true (h.host_registered);
  g_bus_unwatch_name (watcher_watch_id);

  /* Export mock StatusNotifierItem + DBusMenu on app_conn. */
  item_info = g_dbus_node_info_new_for_xml (mock_item_xml, &error);
  g_assert_no_error (error);
  menu_info = g_dbus_node_info_new_for_xml (mock_menu_xml, &error);
  g_assert_no_error (error);

  item_reg_id = g_dbus_connection_register_object (
      app_conn, "/StatusNotifierItem", item_info->interfaces[0],
      &mock_item_vtable, &st, NULL, &error);
  g_assert_no_error (error);
  menu_reg_id = g_dbus_connection_register_object (
      app_conn, "/MenuBar", menu_info->interfaces[0],
      &mock_menu_vtable, &st, NULL, &error);
  g_assert_no_error (error);

  /* Register using object-path-only form (as Electron/AppIndicator does). */
  g_dbus_connection_call (
      app_conn,
      "org.kde.StatusNotifierWatcher",
      "/StatusNotifierWatcher",
      "org.kde.StatusNotifierWatcher",
      "RegisterStatusNotifierItem",
      g_variant_new ("(s)", "/StatusNotifierItem"),
      NULL, G_DBUS_CALL_FLAGS_NONE, 2000, NULL,
      on_register_item_cb, &h);
  g_assert_true (wait_until (pred_item_registered, &h, 2000));

  /* Icon must appear, be visible, have ARGB32->RGBA decoded pixbuf & tooltip. */
  g_assert_true (wait_until (pred_icon_added, &h, 2000));
  g_assert_nonnull (h.icon);
  g_assert_true (gtk_widget_get_visible (h.icon));

  {
    GtkWidget *img = gtk_bin_get_child (GTK_BIN (h.icon));
    GdkPixbuf *pb = gtk_image_get_pixbuf (GTK_IMAGE (img));
    guchar *px;
    gchar *tip;

    g_assert_nonnull (pb);
    g_assert_cmpint (gdk_pixbuf_get_width (pb), ==, 22);
    g_assert_cmpint (gdk_pixbuf_get_height (pb), ==, 22);
    px = gdk_pixbuf_get_pixels (pb);
    g_assert_cmpuint (px[0], ==, 0x12); /* R */
    g_assert_cmpuint (px[1], ==, 0x88); /* G */
    g_assert_cmpuint (px[2], ==, 0xee); /* B */
    g_assert_cmpuint (px[3], ==, 0xff); /* A */

    tip = gtk_widget_get_tooltip_text (h.icon);
    g_assert_cmpstr (tip, ==, "Mock Title\nStatus body");
    g_free (tip);
  }

  /* Passive hides icon; Active shows it again. */
  g_free (st.status);
  st.status = g_strdup ("Passive");
  g_dbus_connection_emit_signal (app_conn, NULL, "/StatusNotifierItem",
                                 "org.kde.StatusNotifierItem", "NewStatus",
                                 g_variant_new ("(s)", "Passive"), &error);
  g_assert_no_error (error);
  g_assert_true (wait_until (pred_icon_hidden, &h, 2000));

  g_free (st.status);
  st.status = g_strdup ("Active");
  g_dbus_connection_emit_signal (app_conn, NULL, "/StatusNotifierItem",
                                 "org.kde.StatusNotifierItem", "NewStatus",
                                 g_variant_new ("(s)", "Active"), &error);
  g_assert_no_error (error);
  g_assert_true (wait_until (pred_icon_shown, &h, 2000));

  /* Synthetic left-click -> Activate, middle-click -> SecondaryActivate, scroll -> Scroll. */
  {
    GdkEventButton ev;
    GdkEventScroll sev;

    memset (&ev, 0, sizeof (ev));
    ev.type = GDK_BUTTON_PRESS;
    ev.window = gtk_widget_get_window (h.icon);
    ev.button = 1;
    gtk_widget_event (h.icon, (GdkEvent *) &ev);
    g_assert_true (wait_until (pred_activate_called, &st, 2000));

    ev.button = 2;
    gtk_widget_event (h.icon, (GdkEvent *) &ev);
    g_assert_true (wait_until (pred_secondary_called, &st, 2000));

    memset (&sev, 0, sizeof (sev));
    sev.type = GDK_SCROLL;
    sev.window = gtk_widget_get_window (h.icon);
    sev.direction = GDK_SCROLL_UP;
    gtk_widget_event (h.icon, (GdkEvent *) &sev);
    g_assert_true (wait_until (pred_scroll_called, &st, 2000));
    g_assert_cmpint (st.scroll_last_delta, ==, 1);
  }

  /* Fetch DBusMenu, inspect items, activate first item -> Event("clicked"). */
  sni_dbusmenu_fetch (host_conn,
                      g_dbus_connection_get_unique_name (app_conn),
                      "/MenuBar",
                      on_menu_ready, &h);
  g_assert_true (wait_until (pred_menu_ready, &h, 2000));
  g_assert_nonnull (h.fetched_menu);
  g_assert_cmpint (st.about_to_show_calls, ==, 1);
  {
    GList *children = gtk_container_get_children (GTK_CONTAINER (h.fetched_menu));
    g_assert_cmpuint (g_list_length (children), ==, 3);
    g_assert_true (GTK_IS_MENU_ITEM (children->data));
    g_assert_true (GTK_IS_SEPARATOR_MENU_ITEM (children->next->data));
    g_assert_true (GTK_IS_CHECK_MENU_ITEM (children->next->next->data));
    g_assert_true (gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (children->next->next->data)));

    gtk_menu_item_activate (GTK_MENU_ITEM (children->data));
    g_assert_true (wait_until (pred_menu_clicked, &st, 2000));

    g_list_free (children);
    gtk_widget_destroy (GTK_WIDGET (h.fetched_menu));
    g_object_unref (h.fetched_menu);
    h.fetched_menu = NULL;
  }

  /* Disconnecting the app bus connection must auto-unregister and remove the icon. */
  g_dbus_connection_unregister_object (app_conn, item_reg_id);
  g_dbus_connection_unregister_object (app_conn, menu_reg_id);
  g_dbus_connection_close_sync (app_conn, NULL, NULL);
  g_assert_true (wait_until (pred_icon_removed, &h, 2000));

  g_object_unref (mgr);
  gtk_widget_destroy (win);
  g_dbus_node_info_unref (item_info);
  g_dbus_node_info_unref (menu_info);
  g_object_unref (app_conn);
  g_object_unref (host_conn);
  g_free (st.status);
  g_free (st.tooltip_title);
  g_test_dbus_down (dbus);
  g_object_unref (dbus);
}

int
main (int argc, char **argv)
{
  gtk_test_init (&argc, &argv, NULL);
  g_test_add_func ("/notification-area/sni-full-lifecycle", test_sni_full_lifecycle);
  return g_test_run ();
}
