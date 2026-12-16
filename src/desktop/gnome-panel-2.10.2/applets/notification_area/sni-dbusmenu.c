/* sni-dbusmenu.c
 *
 * Lightweight GTK 2 client for com.canonical.dbusmenu using GDBus.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <config.h>
#include <string.h>

#include "sni-dbusmenu.h"

#define DBUSMENU_INTERFACE "com.canonical.dbusmenu"
#define DBUSMENU_TIMEOUT_MS 2000

typedef struct
{
  GDBusConnection *connection;
  gchar *bus_name;
  gchar *object_path;
  gint32 item_id;
} MenuItemData;

static void
menu_item_data_free (gpointer data, GClosure *closure)
{
  MenuItemData *d = data;
  if (d == NULL)
    return;
  if (d->connection != NULL)
    g_object_unref (d->connection);
  g_free (d->bus_name);
  g_free (d->object_path);
  g_free (d);
}

static void
menu_item_activate_cb (GtkMenuItem *menuitem, gpointer user_data)
{
  MenuItemData *d = user_data;
  GVariant *data_var;
  guint32 timestamp;

  if (d == NULL || d->connection == NULL)
    return;

  timestamp = (guint32) gtk_get_current_event_time ();
  data_var = g_variant_new_int32 (0);

  g_dbus_connection_call (d->connection,
                          d->bus_name,
                          d->object_path,
                          DBUSMENU_INTERFACE,
                          "Event",
                          g_variant_new ("(isvu)",
                                         d->item_id,
                                         "clicked",
                                         data_var,
                                         timestamp),
                          NULL,
                          G_DBUS_CALL_FLAGS_NONE,
                          DBUSMENU_TIMEOUT_MS,
                          NULL, NULL, NULL);
}

static GdkPixbuf *
pixbuf_from_icon_data (GVariant *bytes_var)
{
  gconstpointer raw;
  gsize len = 0;
  GdkPixbufLoader *loader;
  GdkPixbuf *pixbuf = NULL;
  GdkPixbuf *scaled = NULL;

  if (bytes_var == NULL)
    return NULL;

  raw = g_variant_get_fixed_array (bytes_var, &len, sizeof (guchar));
  if (raw == NULL || len == 0)
    return NULL;

  loader = gdk_pixbuf_loader_new ();
  if (gdk_pixbuf_loader_write (loader, (const guchar *) raw, len, NULL) &&
      gdk_pixbuf_loader_close (loader, NULL))
    {
      pixbuf = gdk_pixbuf_loader_get_pixbuf (loader);
      if (pixbuf != NULL)
        g_object_ref (pixbuf);
    }
  g_object_unref (loader);

  if (pixbuf != NULL)
    {
      gint w = gdk_pixbuf_get_width (pixbuf);
      gint h = gdk_pixbuf_get_height (pixbuf);
      if (w > 16 || h > 16)
        {
          scaled = gdk_pixbuf_scale_simple (pixbuf, 16, 16, GDK_INTERP_BILINEAR);
          g_object_unref (pixbuf);
          return scaled;
        }
    }

  return pixbuf;
}

static GdkPixbuf *
pixbuf_from_icon_name (const gchar *icon_name)
{
  GtkIconTheme *theme;

  if (icon_name == NULL || icon_name[0] == '\0')
    return NULL;

  if (g_path_is_absolute (icon_name) &&
      g_file_test (icon_name, G_FILE_TEST_IS_REGULAR))
    return gdk_pixbuf_new_from_file_at_scale (icon_name, 16, 16, TRUE, NULL);

  theme = gtk_icon_theme_get_default ();
  if (theme != NULL)
    return gtk_icon_theme_load_icon (theme, icon_name, 16,
                                     GTK_ICON_LOOKUP_USE_BUILTIN, NULL);
  return NULL;
}

static GtkWidget *
build_menu_from_layout (GDBusConnection *connection,
                        const gchar     *bus_name,
                        const gchar     *object_path,
                        GVariant        *item_variant);

typedef struct
{
  GDBusConnection *connection;
  gchar *bus_name;
  gchar *object_path;
  gint32 parent_id;
  GtkWidget *submenu;
  gboolean loaded;
} LazySubmenuData;

static void
lazy_submenu_data_free (gpointer data, GClosure *closure)
{
  LazySubmenuData *d = data;
  if (d == NULL)
    return;
  if (d->connection != NULL)
    g_object_unref (d->connection);
  g_free (d->bus_name);
  g_free (d->object_path);
  g_free (d);
}

static void
populate_menu_children (GtkMenu         *menu,
                        GDBusConnection *connection,
                        const gchar     *bus_name,
                        const gchar     *object_path,
                        GVariant        *children_var)
{
  GVariantIter iter;
  GVariant *child_v;

  if (children_var == NULL)
    return;

  g_variant_iter_init (&iter, children_var);
  while ((child_v = g_variant_iter_next_value (&iter)) != NULL)
    {
      GVariant *unboxed = g_variant_get_variant (child_v);
      if (unboxed != NULL)
        {
          GtkWidget *item = build_menu_from_layout (connection, bus_name, object_path, unboxed);
          if (item != NULL)
            {
              gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);
              gtk_widget_show (item);
            }
          g_variant_unref (unboxed);
        }
      g_variant_unref (child_v);
    }
}

static void
lazy_submenu_get_layout_cb (GObject      *source,
                            GAsyncResult *res,
                            gpointer      user_data)
{
  LazySubmenuData *d = user_data;
  GVariant *reply;
  GVariant *root_item = NULL;
  GVariant *children = NULL;
  GList *old_children, *l;

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, NULL);
  if (reply == NULL)
    return;

  if (d->submenu == NULL || !GTK_IS_MENU (d->submenu))
    {
      g_variant_unref (reply);
      return;
    }

  g_variant_get (reply, "(u@(ia{sv}av))", NULL, &root_item);
  if (root_item != NULL)
    {
      g_variant_get (root_item, "(i@a{sv}@av)", NULL, NULL, &children);
      if (children != NULL)
        {
          old_children = gtk_container_get_children (GTK_CONTAINER (d->submenu));
          for (l = old_children; l != NULL; l = l->next)
            gtk_widget_destroy (GTK_WIDGET (l->data));
          g_list_free (old_children);

          populate_menu_children (GTK_MENU (d->submenu),
                                  d->connection, d->bus_name, d->object_path,
                                  children);
          g_variant_unref (children);
        }
      g_variant_unref (root_item);
    }

  g_variant_unref (reply);
}

static void
lazy_submenu_about_to_show_cb (GObject      *source,
                               GAsyncResult *res,
                               gpointer      user_data)
{
  LazySubmenuData *d = user_data;
  GVariant *reply;
  const gchar *props[] = {
    "type", "label", "enabled", "visible",
    "icon-name", "icon-data", "toggle-type", "toggle-state",
    "children-display", NULL
  };

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, NULL);
  if (reply != NULL)
    g_variant_unref (reply);

  if (d->submenu == NULL || !GTK_IS_MENU (d->submenu))
    return;

  g_dbus_connection_call (d->connection,
                          d->bus_name,
                          d->object_path,
                          DBUSMENU_INTERFACE,
                          "GetLayout",
                          g_variant_new ("(ii^as)", d->parent_id, 2, props),
                          G_VARIANT_TYPE ("(u(ia{sv}av))"),
                          G_DBUS_CALL_FLAGS_NONE,
                          DBUSMENU_TIMEOUT_MS,
                          NULL,
                          lazy_submenu_get_layout_cb,
                          d);
}

static void
lazy_submenu_select_cb (GtkItem *item, gpointer user_data)
{
  LazySubmenuData *d = user_data;
  if (d->loaded)
    return;
  d->loaded = TRUE;

  g_dbus_connection_call (d->connection,
                          d->bus_name,
                          d->object_path,
                          DBUSMENU_INTERFACE,
                          "AboutToShow",
                          g_variant_new ("(i)", d->parent_id),
                          G_VARIANT_TYPE ("(b)"),
                          G_DBUS_CALL_FLAGS_NONE,
                          DBUSMENU_TIMEOUT_MS,
                          NULL,
                          lazy_submenu_about_to_show_cb,
                          d);
}

static GtkWidget *
build_menu_from_layout (GDBusConnection *connection,
                        const gchar     *bus_name,
                        const gchar     *object_path,
                        GVariant        *item_variant)
{
  gint32 id = 0;
  GVariant *props = NULL;
  GVariant *children = NULL;
  GVariantDict dict;
  const gchar *type = NULL;
  const gchar *label = NULL;
  const gchar *icon_name = NULL;
  const gchar *toggle_type = NULL;
  const gchar *children_display = NULL;
  gboolean enabled = TRUE;
  gboolean visible = TRUE;
  gint32 toggle_state = -1;
  GVariant *icon_data = NULL;
  GtkWidget *widget = NULL;
  gsize n_children = 0;

  if (item_variant == NULL)
    return NULL;

  g_variant_get (item_variant, "(i@a{sv}@av)", &id, &props, &children);
  g_variant_dict_init (&dict, props);

  g_variant_dict_lookup (&dict, "visible", "b", &visible);
  if (!visible)
    {
      g_variant_dict_clear (&dict);
      if (props != NULL)
        g_variant_unref (props);
      if (children != NULL)
        g_variant_unref (children);
      return NULL;
    }

  g_variant_dict_lookup (&dict, "type", "&s", &type);
  g_variant_dict_lookup (&dict, "label", "&s", &label);
  g_variant_dict_lookup (&dict, "enabled", "b", &enabled);
  g_variant_dict_lookup (&dict, "icon-name", "&s", &icon_name);
  g_variant_dict_lookup (&dict, "toggle-type", "&s", &toggle_type);
  g_variant_dict_lookup (&dict, "toggle-state", "i", &toggle_state);
  g_variant_dict_lookup (&dict, "children-display", "&s", &children_display);
  icon_data = g_variant_dict_lookup_value (&dict, "icon-data", G_VARIANT_TYPE ("ay"));

  if (children != NULL)
    n_children = g_variant_n_children (children);

  if (g_strcmp0 (type, "separator") == 0)
    {
      widget = gtk_separator_menu_item_new ();
    }
  else
    {
      const gchar *text = (label != NULL) ? label : "";
      gboolean is_submenu = (n_children > 0) ||
                            (g_strcmp0 (children_display, "submenu") == 0);

      if (g_strcmp0 (toggle_type, "checkmark") == 0 ||
          g_strcmp0 (toggle_type, "radio") == 0)
        {
          widget = gtk_check_menu_item_new_with_mnemonic (text);
          if (g_strcmp0 (toggle_type, "radio") == 0)
            gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (widget), TRUE);
          if (toggle_state == 1)
            gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (widget), TRUE);
          else if (toggle_state < 0)
            gtk_check_menu_item_set_inconsistent (GTK_CHECK_MENU_ITEM (widget), TRUE);
        }
      else
        {
          GdkPixbuf *pixbuf = NULL;
          if (icon_data != NULL)
            pixbuf = pixbuf_from_icon_data (icon_data);
          if (pixbuf == NULL && icon_name != NULL)
            pixbuf = pixbuf_from_icon_name (icon_name);

          if (pixbuf != NULL)
            {
              GtkWidget *img = gtk_image_new_from_pixbuf (pixbuf);
              widget = gtk_image_menu_item_new_with_mnemonic (text);
              gtk_image_menu_item_set_image (GTK_IMAGE_MENU_ITEM (widget), img);
              g_object_unref (pixbuf);
            }
          else
            {
              widget = gtk_menu_item_new_with_mnemonic (text);
            }
        }

      gtk_widget_set_sensitive (widget, enabled);

      if (is_submenu)
        {
          GtkWidget *sub = gtk_menu_new ();
          if (n_children > 0)
            {
              populate_menu_children (GTK_MENU (sub), connection, bus_name, object_path, children);
            }
          else
            {
              LazySubmenuData *ld = g_new0 (LazySubmenuData, 1);
              ld->connection = g_object_ref (connection);
              ld->bus_name = g_strdup (bus_name);
              ld->object_path = g_strdup (object_path);
              ld->parent_id = id;
              ld->submenu = sub;
              g_object_add_weak_pointer (G_OBJECT (sub), (gpointer *) &ld->submenu);
              g_signal_connect_data (widget, "select",
                                     G_CALLBACK (lazy_submenu_select_cb),
                                     ld, lazy_submenu_data_free, 0);
            }
          gtk_menu_item_set_submenu (GTK_MENU_ITEM (widget), sub);
        }
      else
        {
          MenuItemData *md = g_new0 (MenuItemData, 1);
          md->connection = g_object_ref (connection);
          md->bus_name = g_strdup (bus_name);
          md->object_path = g_strdup (object_path);
          md->item_id = id;
          g_signal_connect_data (widget, "activate",
                                 G_CALLBACK (menu_item_activate_cb),
                                 md, menu_item_data_free, 0);
        }
    }

  if (icon_data != NULL)
    g_variant_unref (icon_data);
  g_variant_dict_clear (&dict);
  if (props != NULL)
    g_variant_unref (props);
  if (children != NULL)
    g_variant_unref (children);

  return widget;
}

typedef struct
{
  GDBusConnection *connection;
  gchar *bus_name;
  gchar *object_path;
  SniDbusMenuReadyCallback callback;
  gpointer user_data;
} FetchData;

static void
fetch_data_free (FetchData *fd)
{
  if (fd == NULL)
    return;
  if (fd->connection != NULL)
    g_object_unref (fd->connection);
  g_free (fd->bus_name);
  g_free (fd->object_path);
  g_free (fd);
}

static void
fetch_get_layout_cb (GObject      *source,
                     GAsyncResult *res,
                     gpointer      user_data)
{
  FetchData *fd = user_data;
  GVariant *reply;
  GtkWidget *menu = NULL;

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, NULL);
  if (reply != NULL)
    {
      GVariant *root_item = NULL;
      GVariant *children = NULL;

      g_variant_get (reply, "(u@(ia{sv}av))", NULL, &root_item);
      if (root_item != NULL)
        {
          g_variant_get (root_item, "(i@a{sv}@av)", NULL, NULL, &children);
          if (children != NULL && g_variant_n_children (children) > 0)
            {
              menu = gtk_menu_new ();
              populate_menu_children (GTK_MENU (menu),
                                      fd->connection, fd->bus_name, fd->object_path,
                                      children);
            }
          if (children != NULL)
            g_variant_unref (children);
          g_variant_unref (root_item);
        }
      g_variant_unref (reply);
    }

  if (fd->callback != NULL)
    fd->callback (menu != NULL ? GTK_MENU (menu) : NULL, fd->user_data);
  else if (menu != NULL)
    {
      g_object_ref_sink (menu);
      gtk_widget_destroy (menu);
      g_object_unref (menu);
    }

  fetch_data_free (fd);
}

static void
fetch_about_to_show_cb (GObject      *source,
                        GAsyncResult *res,
                        gpointer      user_data)
{
  FetchData *fd = user_data;
  GVariant *reply;
  const gchar *props[] = {
    "type", "label", "enabled", "visible",
    "icon-name", "icon-data", "toggle-type", "toggle-state",
    "children-display", NULL
  };

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, NULL);
  if (reply != NULL)
    g_variant_unref (reply);

  g_dbus_connection_call (fd->connection,
                          fd->bus_name,
                          fd->object_path,
                          DBUSMENU_INTERFACE,
                          "GetLayout",
                          g_variant_new ("(ii^as)", 0, -1, props),
                          G_VARIANT_TYPE ("(u(ia{sv}av))"),
                          G_DBUS_CALL_FLAGS_NONE,
                          DBUSMENU_TIMEOUT_MS,
                          NULL,
                          fetch_get_layout_cb,
                          fd);
}

void
sni_dbusmenu_fetch (GDBusConnection          *connection,
                    const gchar              *bus_name,
                    const gchar              *object_path,
                    SniDbusMenuReadyCallback  callback,
                    gpointer                  user_data)
{
  FetchData *fd;

  g_return_if_fail (G_IS_DBUS_CONNECTION (connection));
  g_return_if_fail (bus_name != NULL && object_path != NULL);

  fd = g_new0 (FetchData, 1);
  fd->connection = g_object_ref (connection);
  fd->bus_name = g_strdup (bus_name);
  fd->object_path = g_strdup (object_path);
  fd->callback = callback;
  fd->user_data = user_data;

  g_dbus_connection_call (connection,
                          bus_name,
                          object_path,
                          DBUSMENU_INTERFACE,
                          "AboutToShow",
                          g_variant_new ("(i)", 0),
                          G_VARIANT_TYPE ("(b)"),
                          G_DBUS_CALL_FLAGS_NONE,
                          DBUSMENU_TIMEOUT_MS,
                          NULL,
                          fetch_about_to_show_cb,
                          fd);
}

typedef struct
{
  GtkWidget *anchor;
  guint button;
  guint32 activate_time;
} PopupData;

static void
popup_data_free (PopupData *pd)
{
  if (pd == NULL)
    return;
  if (pd->anchor != NULL)
    g_object_remove_weak_pointer (G_OBJECT (pd->anchor), (gpointer *) &pd->anchor);
  g_free (pd);
}

static void
popup_position_func (GtkMenu  *menu,
                     gint     *x,
                     gint     *y,
                     gboolean *push_in,
                     gpointer  user_data)
{
  GtkWidget *anchor = user_data;
  GdkWindow *win;
  GdkScreen *screen;
  GdkRectangle mon;
  GtkRequisition req;
  gint ox = 0, oy = 0;
  gint mon_num;

  *push_in = TRUE;

  if (anchor == NULL || !gtk_widget_get_realized (anchor))
    return;

  win = gtk_widget_get_window (anchor);
  if (win == NULL)
    return;

  gdk_window_get_origin (win, &ox, &oy);
  if (!gtk_widget_get_has_window (anchor))
    {
      ox += anchor->allocation.x;
      oy += anchor->allocation.y;
    }

  gtk_widget_size_request (GTK_WIDGET (menu), &req);
  screen = gtk_widget_get_screen (anchor);
  mon_num = gdk_screen_get_monitor_at_point (screen, ox, oy);
  gdk_screen_get_monitor_geometry (screen, mon_num, &mon);

  *x = ox;
  if (*x + req.width > mon.x + mon.width)
    *x = MAX (mon.x, mon.x + mon.width - req.width);

  /* Open below if in upper half of monitor, above if in lower half. */
  if (oy + anchor->allocation.height + req.height <= mon.y + mon.height)
    *y = oy + anchor->allocation.height;
  else
    *y = MAX (mon.y, oy - req.height);
}

static gboolean
destroy_menu_idle_cb (gpointer data)
{
  GtkWidget *menu = data;
  gtk_widget_destroy (menu);
  g_object_unref (menu);
  return FALSE;
}

static void
menu_selection_done_cb (GtkMenuShell *shell, gpointer user_data)
{
  /* Defer destroy until after any queued activate handlers finish. */
  g_idle_add (destroy_menu_idle_cb, shell);
}

static void
popup_ready_cb (GtkMenu *menu, gpointer user_data)
{
  PopupData *pd = user_data;

  if (menu != NULL)
    {
      g_object_ref_sink (menu);
      g_signal_connect (menu, "selection-done",
                        G_CALLBACK (menu_selection_done_cb), NULL);
      if (pd->anchor != NULL && gtk_widget_get_mapped (pd->anchor))
        {
          gtk_menu_set_screen (menu, gtk_widget_get_screen (pd->anchor));
          gtk_menu_popup (menu, NULL, NULL,
                          popup_position_func, pd->anchor,
                          pd->button, pd->activate_time);
        }
      else
        {
          gtk_widget_destroy (GTK_WIDGET (menu));
          g_object_unref (menu);
        }
    }

  popup_data_free (pd);
}

void
sni_dbusmenu_popup_for_widget (GDBusConnection *connection,
                               const gchar     *bus_name,
                               const gchar     *object_path,
                               GtkWidget       *anchor_widget,
                               guint            button,
                               guint32          activate_time)
{
  PopupData *pd;

  g_return_if_fail (G_IS_DBUS_CONNECTION (connection));
  g_return_if_fail (bus_name != NULL && object_path != NULL);
  g_return_if_fail (GTK_IS_WIDGET (anchor_widget));

  pd = g_new0 (PopupData, 1);
  pd->anchor = anchor_widget;
  pd->button = button;
  pd->activate_time = activate_time;
  g_object_add_weak_pointer (G_OBJECT (anchor_widget), (gpointer *) &pd->anchor);

  sni_dbusmenu_fetch (connection, bus_name, object_path, popup_ready_cb, pd);
}
