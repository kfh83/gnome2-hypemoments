/* sni-manager.c
 *
 * StatusNotifierHost manager for gnome-panel's Notification Area applet.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <config.h>
#include <string.h>
#include <unistd.h>

#include "sni-manager.h"
#include "sni-watcher.h"
#include "sni-dbusmenu.h"

#define WATCHER_OBJECT_PATH "/StatusNotifierWatcher"
#define KDE_WATCHER_IFACE   "org.kde.StatusNotifierWatcher"
#define FDO_WATCHER_IFACE   "org.freedesktop.StatusNotifierWatcher"
#define KDE_ITEM_IFACE      "org.kde.StatusNotifierItem"
#define FDO_ITEM_IFACE      "org.freedesktop.StatusNotifierItem"
#define DBUS_PROPS_IFACE    "org.freedesktop.DBus.Properties"

#define SNI_DEFAULT_ICON_SIZE 22
#define SNI_CALL_TIMEOUT_MS   2000

enum
{
  ICON_ADDED,
  ICON_REMOVED,
  LAST_SIGNAL
};

static guint manager_signals[LAST_SIGNAL] = { 0 };
static guint host_counter = 0;

typedef struct
{
  SniManager *manager;
  gchar *key;            /* "bus_name/object/path" */
  gchar *bus_name;
  gchar *object_path;
  gchar *item_iface;     /* KDE_ITEM_IFACE or FDO_ITEM_IFACE */

  GCancellable *cancellable;
  guint kde_sig_id;
  guint fdo_sig_id;
  guint props_sig_id;
  guint name_watch_id;

  GtkWidget *widget;     /* GtkEventBox */
  GtkWidget *image;      /* GtkImage */
  gboolean added_emitted;

  /* Cached SNI properties */
  gchar *id;
  gchar *title;
  gchar *status;
  gchar *icon_name;
  gchar *attention_icon_name;
  gchar *overlay_icon_name;
  gchar *icon_theme_path;
  gchar *menu_path;
  gchar *tooltip_title;
  gchar *tooltip_body;
  gboolean item_is_menu;

  GVariant *icon_pixmap;
  GVariant *attention_icon_pixmap;
  GVariant *overlay_icon_pixmap;
} SniItem;

struct _SniManager
{
  GObject parent_instance;

  GDBusConnection *connection;
  GCancellable *cancellable;
  SniWatcher *watcher;

  gchar *host_name;
  guint host_name_id;
  guint kde_watcher_watch_id;
  guint fdo_watcher_watch_id;
  guint kde_watcher_sig_id;
  guint fdo_watcher_sig_id;

  gint icon_size;
  GHashTable *items; /* key -> SniItem* */
};

struct _SniManagerClass
{
  GObjectClass parent_class;

  void (*icon_added)   (SniManager *manager, GtkWidget *widget);
  void (*icon_removed) (SniManager *manager, GtkWidget *widget);
};

G_DEFINE_TYPE (SniManager, sni_manager, G_TYPE_OBJECT)

static void sni_item_refresh_properties (SniItem *item, const gchar *iface);
static void sni_item_update_icon (SniItem *item);
static void sni_item_update_tooltip (SniItem *item);
static void sni_item_update_visibility (SniItem *item);
static void sni_manager_remove_item (SniManager *manager, const gchar *key);

static gboolean
sni_item_has_menu (SniItem *item)
{
  return item->menu_path != NULL &&
         item->menu_path[0] == '/' &&
         strcmp (item->menu_path, "/") != 0;
}

static GdkPixbuf *
pixbuf_from_sni_pixmap_array (GVariant *array, gint target_size)
{
  GVariantIter iter;
  gint32 w, h;
  GVariant *bytes_v;
  gint32 best_w = 0, best_h = 0;
  GVariant *best_bytes = NULL;
  gconstpointer raw;
  gsize raw_len = 0;
  GdkPixbuf *pixbuf;
  guchar *pixels;
  gint rowstride;
  gint y, x;

  if (array == NULL || !g_variant_is_of_type (array, G_VARIANT_TYPE ("a(iiay)")))
    return NULL;

  /* Choose smallest image >= target_size, or largest available otherwise. */
  g_variant_iter_init (&iter, array);
  while (g_variant_iter_next (&iter, "(ii@ay)", &w, &h, &bytes_v))
    {
      gsize n = 0;
      g_variant_get_fixed_array (bytes_v, &n, sizeof (guchar));
      if (w > 0 && h > 0 && w <= 1024 && h <= 1024 &&
          n == (gsize) w * (gsize) h * 4)
        {
          gboolean pick = FALSE;
          if (best_bytes == NULL)
            {
              pick = TRUE;
            }
          else
            {
              gboolean cur_ge = (w >= target_size && h >= target_size);
              gboolean best_ge = (best_w >= target_size && best_h >= target_size);
              if (cur_ge && !best_ge)
                pick = TRUE;
              else if (cur_ge && best_ge && w < best_w)
                pick = TRUE;
              else if (!cur_ge && !best_ge && w > best_w)
                pick = TRUE;
            }

          if (pick)
            {
              if (best_bytes != NULL)
                g_variant_unref (best_bytes);
              best_bytes = g_variant_ref (bytes_v);
              best_w = w;
              best_h = h;
            }
        }
      g_variant_unref (bytes_v);
    }

  if (best_bytes == NULL)
    return NULL;

  raw = g_variant_get_fixed_array (best_bytes, &raw_len, sizeof (guchar));
  pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, best_w, best_h);
  pixels = gdk_pixbuf_get_pixels (pixbuf);
  rowstride = gdk_pixbuf_get_rowstride (pixbuf);

  /* SNI pixmaps are network byte order (big-endian) ARGB32. */
  for (y = 0; y < best_h; y++)
    {
      const guchar *src = (const guchar *) raw + (gsize) y * (gsize) best_w * 4;
      guchar *dst = pixels + y * rowstride;
      for (x = 0; x < best_w; x++)
        {
          dst[0] = src[1]; /* R */
          dst[1] = src[2]; /* G */
          dst[2] = src[3]; /* B */
          dst[3] = src[0]; /* A */
          src += 4;
          dst += 4;
        }
    }

  g_variant_unref (best_bytes);

  if (best_w != target_size || best_h != target_size)
    {
      gint sw = target_size;
      gint sh = target_size;
      GdkPixbuf *scaled;

      if (best_w > best_h)
        sh = MAX (1, (best_h * target_size) / best_w);
      else if (best_h > best_w)
        sw = MAX (1, (best_w * target_size) / best_h);

      scaled = gdk_pixbuf_scale_simple (pixbuf, sw, sh, GDK_INTERP_BILINEAR);
      g_object_unref (pixbuf);
      pixbuf = scaled;
    }

  return pixbuf;
}

static GdkPixbuf *
load_icon_from_dir (const gchar *dir, const gchar *name, gint size)
{
  static const gchar *const exts[] = { "", ".png", ".svg", ".xpm", NULL };
  gint i;

  if (dir == NULL || dir[0] == '\0' || name == NULL || name[0] == '\0')
    return NULL;

  for (i = 0; exts[i] != NULL; i++)
    {
      gchar *fname = g_strconcat (name, exts[i], NULL);
      gchar *path = g_build_filename (dir, fname, NULL);
      g_free (fname);

      if (g_file_test (path, G_FILE_TEST_IS_REGULAR))
        {
          GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale (path, size, size, TRUE, NULL);
          g_free (path);
          if (pb != NULL)
            return pb;
        }
      else
        {
          g_free (path);
        }
    }

  return NULL;
}

static GdkPixbuf *
load_named_icon (const gchar *icon_name, const gchar *theme_path, gint size)
{
  GtkIconTheme *theme;
  GdkPixbuf *pixbuf = NULL;

  if (icon_name == NULL || icon_name[0] == '\0')
    return NULL;

  /* 1. Absolute path to an icon file. */
  if (g_path_is_absolute (icon_name) &&
      g_file_test (icon_name, G_FILE_TEST_IS_REGULAR))
    return gdk_pixbuf_new_from_file_at_scale (icon_name, size, size, TRUE, NULL);

  /* 2. App-supplied IconThemePath (common in Electron / AppIndicator apps). */
  if (theme_path != NULL && theme_path[0] != '\0')
    {
      pixbuf = load_icon_from_dir (theme_path, icon_name, size);
      if (pixbuf != NULL)
        return pixbuf;

      theme = gtk_icon_theme_new ();
      {
        const gchar *paths[2] = { theme_path, NULL };
        gtk_icon_theme_set_search_path (theme, paths, 1);
      }
      pixbuf = gtk_icon_theme_load_icon (theme, icon_name, size,
                                         GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
      g_object_unref (theme);
      if (pixbuf != NULL)
        return pixbuf;
    }

  /* 3. System default icon theme. */
  theme = gtk_icon_theme_get_default ();
  if (theme != NULL)
    {
      pixbuf = gtk_icon_theme_load_icon (theme, icon_name, size,
                                         GTK_ICON_LOOKUP_USE_BUILTIN | GTK_ICON_LOOKUP_FORCE_SIZE,
                                         NULL);
      if (pixbuf != NULL)
        return pixbuf;
    }

  return NULL;
}

static void
sni_item_update_icon (SniItem *item)
{
  gint size = item->manager->icon_size;
  GdkPixbuf *main_pb = NULL;
  GdkPixbuf *overlay_pb = NULL;
  gboolean attention;

  if (item->image == NULL)
    return;

  attention = (g_strcmp0 (item->status, "NeedsAttention") == 0);

  if (attention)
    {
      main_pb = load_named_icon (item->attention_icon_name, item->icon_theme_path, size);
      if (main_pb == NULL)
        main_pb = pixbuf_from_sni_pixmap_array (item->attention_icon_pixmap, size);
    }

  if (main_pb == NULL)
    main_pb = load_named_icon (item->icon_name, item->icon_theme_path, size);
  if (main_pb == NULL)
    main_pb = pixbuf_from_sni_pixmap_array (item->icon_pixmap, size);

  if (main_pb == NULL)
    {
      GtkIconTheme *theme = gtk_icon_theme_get_default ();
      if (theme != NULL)
        main_pb = gtk_icon_theme_load_icon (theme, "image-missing", size,
                                            GTK_ICON_LOOKUP_USE_BUILTIN | GTK_ICON_LOOKUP_FORCE_SIZE,
                                            NULL);
    }

  if (main_pb != NULL)
    {
      overlay_pb = load_named_icon (item->overlay_icon_name, item->icon_theme_path, size);
      if (overlay_pb == NULL)
        overlay_pb = pixbuf_from_sni_pixmap_array (item->overlay_icon_pixmap, size);

      if (overlay_pb != NULL)
        {
          GdkPixbuf *composited = gdk_pixbuf_copy (main_pb);
          gint mw = gdk_pixbuf_get_width (composited);
          gint mh = gdk_pixbuf_get_height (composited);
          gint ow = gdk_pixbuf_get_width (overlay_pb);
          gint oh = gdk_pixbuf_get_height (overlay_pb);
          gint cw = MIN (mw, ow);
          gint ch = MIN (mh, oh);

          gdk_pixbuf_composite (overlay_pb, composited,
                                mw - cw, mh - ch, cw, ch,
                                mw - cw, mh - ch, 1.0, 1.0,
                                GDK_INTERP_BILINEAR, 255);
          g_object_unref (overlay_pb);
          g_object_unref (main_pb);
          main_pb = composited;
        }

      gtk_image_set_from_pixbuf (GTK_IMAGE (item->image), main_pb);
      g_object_unref (main_pb);
    }
}

static void
sni_item_update_tooltip (SniItem *item)
{
  gchar *tip = NULL;

  if (item->widget == NULL)
    return;

  if (item->tooltip_title != NULL && item->tooltip_title[0] != '\0')
    {
      if (item->tooltip_body != NULL && item->tooltip_body[0] != '\0')
        tip = g_strdup_printf ("%s\n%s", item->tooltip_title, item->tooltip_body);
      else
        tip = g_strdup (item->tooltip_title);
    }
  else if (item->title != NULL && item->title[0] != '\0')
    {
      tip = g_strdup (item->title);
    }
  else if (item->id != NULL && item->id[0] != '\0')
    {
      tip = g_strdup (item->id);
    }

  gtk_widget_set_tooltip_text (item->widget, tip);
  g_free (tip);
}

static void
sni_item_update_visibility (SniItem *item)
{
  if (item->widget == NULL)
    return;

  if (g_strcmp0 (item->status, "Passive") == 0)
    gtk_widget_hide (item->widget);
  else
    gtk_widget_show (item->widget);
}

static void
activate_fallback_cb (GObject      *source,
                      GAsyncResult *res,
                      gpointer      user_data)
{
  SniItem *item = user_data;
  GError *error = NULL;
  GVariant *reply;

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, &error);
  if (reply != NULL)
    {
      g_variant_unref (reply);
      return;
    }

  if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    {
      g_error_free (error);
      return;
    }
  g_error_free (error);

  /* Some AppIndicator items do not implement Activate; fall back to DBusMenu. */
  if (sni_item_has_menu (item) && item->widget != NULL)
    {
      sni_dbusmenu_popup_for_widget (item->manager->connection,
                                     item->bus_name,
                                     item->menu_path,
                                     item->widget,
                                     1,
                                     gtk_get_current_event_time ());
    }
}

static gboolean
sni_item_button_press_cb (GtkWidget      *widget,
                          GdkEventButton *event,
                          gpointer        user_data)
{
  SniItem *item = user_data;
  gint32 rx = (gint32) event->x_root;
  gint32 ry = (gint32) event->y_root;

  if (item->manager->connection == NULL)
    return FALSE;

  if (event->button == 1)
    {
      if (item->item_is_menu && sni_item_has_menu (item))
        {
          sni_dbusmenu_popup_for_widget (item->manager->connection,
                                         item->bus_name,
                                         item->menu_path,
                                         widget,
                                         event->button,
                                         event->time);
        }
      else
        {
          g_dbus_connection_call (item->manager->connection,
                                  item->bus_name,
                                  item->object_path,
                                  item->item_iface,
                                  "Activate",
                                  g_variant_new ("(ii)", rx, ry),
                                  NULL,
                                  G_DBUS_CALL_FLAGS_NONE,
                                  SNI_CALL_TIMEOUT_MS,
                                  item->cancellable,
                                  activate_fallback_cb,
                                  item);
        }
      return TRUE;
    }
  if (event->button == 2)
    {
      g_dbus_connection_call (item->manager->connection,
                              item->bus_name,
                              item->object_path,
                              item->item_iface,
                              "SecondaryActivate",
                              g_variant_new ("(ii)", rx, ry),
                              NULL,
                              G_DBUS_CALL_FLAGS_NONE,
                              SNI_CALL_TIMEOUT_MS,
                              item->cancellable, NULL, NULL);
      return TRUE;
    }
  if (event->button == 3)
    {
      if (sni_item_has_menu (item))
        {
          sni_dbusmenu_popup_for_widget (item->manager->connection,
                                         item->bus_name,
                                         item->menu_path,
                                         widget,
                                         event->button,
                                         event->time);
        }
      else
        {
          g_dbus_connection_call (item->manager->connection,
                                  item->bus_name,
                                  item->object_path,
                                  item->item_iface,
                                  "ContextMenu",
                                  g_variant_new ("(ii)", rx, ry),
                                  NULL,
                                  G_DBUS_CALL_FLAGS_NONE,
                                  SNI_CALL_TIMEOUT_MS,
                                  item->cancellable, NULL, NULL);
        }
      return TRUE;
    }

  return FALSE;
}

static gboolean
sni_item_scroll_cb (GtkWidget      *widget,
                    GdkEventScroll *event,
                    gpointer        user_data)
{
  SniItem *item = user_data;
  gint32 delta = 0;
  const gchar *orientation = "vertical";

  if (item->manager->connection == NULL)
    return FALSE;

  switch (event->direction)
    {
    case GDK_SCROLL_UP:
      delta = 1;
      orientation = "vertical";
      break;
    case GDK_SCROLL_DOWN:
      delta = -1;
      orientation = "vertical";
      break;
    case GDK_SCROLL_LEFT:
      delta = -1;
      orientation = "horizontal";
      break;
    case GDK_SCROLL_RIGHT:
      delta = 1;
      orientation = "horizontal";
      break;
    default:
      return FALSE;
    }

  g_dbus_connection_call (item->manager->connection,
                          item->bus_name,
                          item->object_path,
                          item->item_iface,
                          "Scroll",
                          g_variant_new ("(is)", delta, orientation),
                          NULL,
                          G_DBUS_CALL_FLAGS_NONE,
                          SNI_CALL_TIMEOUT_MS,
                          item->cancellable, NULL, NULL);
  return TRUE;
}

static void
sni_item_apply_properties (SniItem *item, GVariant *props_dict)
{
  GVariantDict dict;
  const gchar *s;
  gboolean b;
  GVariant *v;

  if (props_dict == NULL)
    return;

  g_variant_dict_init (&dict, props_dict);

  if (g_variant_dict_lookup (&dict, "Id", "&s", &s))
    {
      g_free (item->id);
      item->id = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "Title", "&s", &s))
    {
      g_free (item->title);
      item->title = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "Status", "&s", &s))
    {
      g_free (item->status);
      item->status = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "IconName", "&s", &s))
    {
      g_free (item->icon_name);
      item->icon_name = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "AttentionIconName", "&s", &s))
    {
      g_free (item->attention_icon_name);
      item->attention_icon_name = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "OverlayIconName", "&s", &s))
    {
      g_free (item->overlay_icon_name);
      item->overlay_icon_name = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "IconThemePath", "&s", &s))
    {
      g_free (item->icon_theme_path);
      item->icon_theme_path = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "Menu", "&o", &s))
    {
      g_free (item->menu_path);
      item->menu_path = g_strdup (s);
    }
  if (g_variant_dict_lookup (&dict, "ItemIsMenu", "b", &b))
    item->item_is_menu = b;

  v = g_variant_dict_lookup_value (&dict, "IconPixmap", G_VARIANT_TYPE ("a(iiay)"));
  if (v != NULL)
    {
      if (item->icon_pixmap != NULL)
        g_variant_unref (item->icon_pixmap);
      item->icon_pixmap = v;
    }

  v = g_variant_dict_lookup_value (&dict, "AttentionIconPixmap", G_VARIANT_TYPE ("a(iiay)"));
  if (v != NULL)
    {
      if (item->attention_icon_pixmap != NULL)
        g_variant_unref (item->attention_icon_pixmap);
      item->attention_icon_pixmap = v;
    }

  v = g_variant_dict_lookup_value (&dict, "OverlayIconPixmap", G_VARIANT_TYPE ("a(iiay)"));
  if (v != NULL)
    {
      if (item->overlay_icon_pixmap != NULL)
        g_variant_unref (item->overlay_icon_pixmap);
      item->overlay_icon_pixmap = v;
    }

  v = g_variant_dict_lookup_value (&dict, "ToolTip", G_VARIANT_TYPE ("(sa(iiay)ss)"));
  if (v != NULL)
    {
      const gchar *tt_title = NULL;
      const gchar *tt_body = NULL;
      g_variant_get (v, "(&s@a(iiay)&s&s)", NULL, NULL, &tt_title, &tt_body);
      g_free (item->tooltip_title);
      g_free (item->tooltip_body);
      item->tooltip_title = g_strdup (tt_title);
      item->tooltip_body = g_strdup (tt_body);
      g_variant_unref (v);
    }

  g_variant_dict_clear (&dict);

  sni_item_update_icon (item);
  sni_item_update_tooltip (item);

  if (!item->added_emitted && item->widget != NULL)
    {
      item->added_emitted = TRUE;
      g_signal_emit (item->manager, manager_signals[ICON_ADDED], 0, item->widget);
    }

  sni_item_update_visibility (item);
}

static void
get_all_props_cb (GObject      *source,
                  GAsyncResult *res,
                  gpointer      user_data)
{
  SniItem *item = user_data;
  GError *error = NULL;
  GVariant *reply;

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, &error);
  if (reply == NULL)
    {
      if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
        {
          g_error_free (error);
          return;
        }
      g_error_free (error);

      /* If KDE interface failed on initial probe, retry with freedesktop interface. */
      if (g_strcmp0 (item->item_iface, KDE_ITEM_IFACE) == 0 && !item->added_emitted)
        {
          g_free (item->item_iface);
          item->item_iface = g_strdup (FDO_ITEM_IFACE);
          sni_item_refresh_properties (item, FDO_ITEM_IFACE);
        }
      return;
    }

  {
    GVariant *props = NULL;
    g_variant_get (reply, "(@a{sv})", &props);
    if (props != NULL)
      {
        if (g_variant_n_children (props) == 0 &&
            g_strcmp0 (item->item_iface, KDE_ITEM_IFACE) == 0 &&
            !item->added_emitted)
          {
            g_variant_unref (props);
            g_variant_unref (reply);
            g_free (item->item_iface);
            item->item_iface = g_strdup (FDO_ITEM_IFACE);
            sni_item_refresh_properties (item, FDO_ITEM_IFACE);
            return;
          }
        sni_item_apply_properties (item, props);
        g_variant_unref (props);
      }
  }

  g_variant_unref (reply);
}

static void
sni_item_refresh_properties (SniItem *item, const gchar *iface)
{
  if (item->manager->connection == NULL)
    return;

  g_dbus_connection_call (item->manager->connection,
                          item->bus_name,
                          item->object_path,
                          DBUS_PROPS_IFACE,
                          "GetAll",
                          g_variant_new ("(s)", iface),
                          G_VARIANT_TYPE ("(a{sv})"),
                          G_DBUS_CALL_FLAGS_NONE,
                          SNI_CALL_TIMEOUT_MS,
                          item->cancellable,
                          get_all_props_cb,
                          item);
}

static void
sni_item_signal_cb (GDBusConnection *connection,
                    const gchar     *sender_name,
                    const gchar     *object_path,
                    const gchar     *interface_name,
                    const gchar     *signal_name,
                    GVariant        *parameters,
                    gpointer         user_data)
{
  SniItem *item = user_data;

  if (g_strcmp0 (signal_name, "NewStatus") == 0 &&
      parameters != NULL &&
      g_variant_is_of_type (parameters, G_VARIANT_TYPE ("(s)")))
    {
      const gchar *new_status = NULL;
      g_variant_get (parameters, "(&s)", &new_status);
      g_free (item->status);
      item->status = g_strdup (new_status);
      sni_item_update_icon (item);
      sni_item_update_visibility (item);
      return;
    }

  if (g_strcmp0 (signal_name, "NewIcon") == 0 ||
      g_strcmp0 (signal_name, "NewAttentionIcon") == 0 ||
      g_strcmp0 (signal_name, "NewOverlayIcon") == 0 ||
      g_strcmp0 (signal_name, "NewTitle") == 0 ||
      g_strcmp0 (signal_name, "NewToolTip") == 0 ||
      g_strcmp0 (signal_name, "NewIconThemePath") == 0)
    {
      sni_item_refresh_properties (item, item->item_iface);
    }
}

static void
sni_item_props_changed_cb (GDBusConnection *connection,
                           const gchar     *sender_name,
                           const gchar     *object_path,
                           const gchar     *interface_name,
                           const gchar     *signal_name,
                           GVariant        *parameters,
                           gpointer         user_data)
{
  SniItem *item = user_data;
  const gchar *changed_iface = NULL;
  GVariant *changed_props = NULL;

  if (parameters == NULL || !g_variant_is_of_type (parameters, G_VARIANT_TYPE ("(sa{sv}as)")))
    return;

  g_variant_get (parameters, "(&s@a{sv}@as)", &changed_iface, &changed_props, NULL);
  if (changed_props != NULL)
    {
      if (g_strcmp0 (changed_iface, KDE_ITEM_IFACE) == 0 ||
          g_strcmp0 (changed_iface, FDO_ITEM_IFACE) == 0)
        sni_item_apply_properties (item, changed_props);
      g_variant_unref (changed_props);
    }
}

static void
sni_item_owner_vanished_cb (GDBusConnection *connection,
                            const gchar     *name,
                            gpointer         user_data)
{
  SniItem *item = user_data;
  gchar *key_copy = g_strdup (item->key);
  sni_manager_remove_item (item->manager, key_copy);
  g_free (key_copy);
}

static void
sni_item_free (gpointer data)
{
  SniItem *item = data;
  if (item == NULL)
    return;

  if (item->cancellable != NULL)
    {
      g_cancellable_cancel (item->cancellable);
      g_object_unref (item->cancellable);
    }
  if (item->name_watch_id != 0)
    g_bus_unwatch_name (item->name_watch_id);
  if (item->manager != NULL && item->manager->connection != NULL)
    {
      if (item->kde_sig_id != 0)
        g_dbus_connection_signal_unsubscribe (item->manager->connection, item->kde_sig_id);
      if (item->fdo_sig_id != 0)
        g_dbus_connection_signal_unsubscribe (item->manager->connection, item->fdo_sig_id);
      if (item->props_sig_id != 0)
        g_dbus_connection_signal_unsubscribe (item->manager->connection, item->props_sig_id);
    }

  if (item->widget != NULL)
    {
      GtkWidget *w = item->widget;
      item->widget = NULL;
      item->image = NULL;
      if (item->added_emitted && item->manager != NULL)
        g_signal_emit (item->manager, manager_signals[ICON_REMOVED], 0, w);
      gtk_widget_destroy (w);
      g_object_unref (w);
    }

  g_free (item->key);
  g_free (item->bus_name);
  g_free (item->object_path);
  g_free (item->item_iface);
  g_free (item->id);
  g_free (item->title);
  g_free (item->status);
  g_free (item->icon_name);
  g_free (item->attention_icon_name);
  g_free (item->overlay_icon_name);
  g_free (item->icon_theme_path);
  g_free (item->menu_path);
  g_free (item->tooltip_title);
  g_free (item->tooltip_body);
  if (item->icon_pixmap != NULL)
    g_variant_unref (item->icon_pixmap);
  if (item->attention_icon_pixmap != NULL)
    g_variant_unref (item->attention_icon_pixmap);
  if (item->overlay_icon_pixmap != NULL)
    g_variant_unref (item->overlay_icon_pixmap);
  g_free (item);
}

static gboolean
parse_service_key (const gchar  *service,
                   gchar       **bus_name_out,
                   gchar       **object_path_out,
                   gchar       **key_out)
{
  const gchar *slash;

  if (service == NULL || service[0] == '\0' || service[0] == '/')
    return FALSE;

  slash = strchr (service, '/');
  if (slash != NULL)
    {
      *bus_name_out = g_strndup (service, (gsize) (slash - service));
      *object_path_out = g_strdup (slash);
    }
  else
    {
      *bus_name_out = g_strdup (service);
      *object_path_out = g_strdup ("/StatusNotifierItem");
    }

  if ((*bus_name_out)[0] == '\0')
    {
      g_free (*bus_name_out);
      g_free (*object_path_out);
      return FALSE;
    }

  *key_out = g_strconcat (*bus_name_out, *object_path_out, NULL);
  return TRUE;
}

static void
sni_manager_add_item (SniManager *manager, const gchar *service)
{
  gchar *bus_name = NULL;
  gchar *object_path = NULL;
  gchar *key = NULL;
  SniItem *item;

  if (manager->connection == NULL || manager->items == NULL)
    return;

  if (!parse_service_key (service, &bus_name, &object_path, &key))
    return;

  if (g_hash_table_contains (manager->items, key))
    {
      g_free (bus_name);
      g_free (object_path);
      g_free (key);
      return;
    }

  item = g_new0 (SniItem, 1);
  item->manager = manager;
  item->key = key;
  item->bus_name = bus_name;
  item->object_path = object_path;
  item->item_iface = g_strdup (KDE_ITEM_IFACE);
  item->status = g_strdup ("Active");
  item->cancellable = g_cancellable_new ();

  item->widget = gtk_event_box_new ();
  g_object_ref_sink (item->widget);
  gtk_event_box_set_visible_window (GTK_EVENT_BOX (item->widget), FALSE);
  gtk_widget_add_events (item->widget, GDK_BUTTON_PRESS_MASK | GDK_SCROLL_MASK);

  item->image = gtk_image_new ();
  gtk_misc_set_padding (GTK_MISC (item->image), 1, 0);
  gtk_container_add (GTK_CONTAINER (item->widget), item->image);
  gtk_widget_show (item->image);

  g_signal_connect (item->widget, "button-press-event",
                    G_CALLBACK (sni_item_button_press_cb), item);
  g_signal_connect (item->widget, "scroll-event",
                    G_CALLBACK (sni_item_scroll_cb), item);

  item->kde_sig_id = g_dbus_connection_signal_subscribe (
      manager->connection,
      item->bus_name,
      KDE_ITEM_IFACE,
      NULL,
      item->object_path,
      NULL,
      G_DBUS_SIGNAL_FLAGS_NONE,
      sni_item_signal_cb,
      item, NULL);
  item->fdo_sig_id = g_dbus_connection_signal_subscribe (
      manager->connection,
      item->bus_name,
      FDO_ITEM_IFACE,
      NULL,
      item->object_path,
      NULL,
      G_DBUS_SIGNAL_FLAGS_NONE,
      sni_item_signal_cb,
      item, NULL);
  item->props_sig_id = g_dbus_connection_signal_subscribe (
      manager->connection,
      item->bus_name,
      DBUS_PROPS_IFACE,
      "PropertiesChanged",
      item->object_path,
      NULL,
      G_DBUS_SIGNAL_FLAGS_NONE,
      sni_item_props_changed_cb,
      item, NULL);

  item->name_watch_id = g_bus_watch_name_on_connection (
      manager->connection,
      item->bus_name,
      G_BUS_NAME_WATCHER_FLAGS_NONE,
      NULL,
      sni_item_owner_vanished_cb,
      item, NULL);

  g_hash_table_insert (manager->items, item->key, item);
  sni_item_refresh_properties (item, item->item_iface);
}

static void
sni_manager_remove_item (SniManager *manager, const gchar *service)
{
  gchar *bus_name = NULL;
  gchar *object_path = NULL;
  gchar *key = NULL;

  if (manager->items == NULL || service == NULL)
    return;

  if (g_hash_table_remove (manager->items, service))
    return;

  if (parse_service_key (service, &bus_name, &object_path, &key))
    {
      g_hash_table_remove (manager->items, key);
      g_free (bus_name);
      g_free (object_path);
      g_free (key);
    }
}

static void
watcher_signal_cb (GDBusConnection *connection,
                   const gchar     *sender_name,
                   const gchar     *object_path,
                   const gchar     *interface_name,
                   const gchar     *signal_name,
                   GVariant        *parameters,
                   gpointer         user_data)
{
  SniManager *manager = SNI_MANAGER (user_data);
  const gchar *service = NULL;

  if (parameters == NULL || !g_variant_is_of_type (parameters, G_VARIANT_TYPE ("(s)")))
    return;

  g_variant_get (parameters, "(&s)", &service);

  if (g_strcmp0 (signal_name, "StatusNotifierItemRegistered") == 0)
    sni_manager_add_item (manager, service);
  else if (g_strcmp0 (signal_name, "StatusNotifierItemUnregistered") == 0)
    sni_manager_remove_item (manager, service);
}

static void
watcher_get_items_cb (GObject      *source,
                      GAsyncResult *res,
                      gpointer      user_data)
{
  SniManager *manager = user_data;
  GError *error = NULL;
  GVariant *reply;

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), res, &error);
  if (reply == NULL)
    {
      if (error != NULL)
        g_error_free (error);
      return;
    }

  {
    GVariant *val = NULL;
    g_variant_get (reply, "(v)", &val);
    if (val != NULL && g_variant_is_of_type (val, G_VARIANT_TYPE ("as")))
      {
        GVariantIter iter;
        const gchar *service = NULL;
        g_variant_iter_init (&iter, val);
        while (g_variant_iter_next (&iter, "&s", &service))
          sni_manager_add_item (manager, service);
      }
    if (val != NULL)
      g_variant_unref (val);
  }

  g_variant_unref (reply);
}

static void
connect_to_watcher (SniManager *manager, const gchar *watcher_iface)
{
  if (manager->connection == NULL)
    return;

  g_dbus_connection_call (manager->connection,
                          watcher_iface,
                          WATCHER_OBJECT_PATH,
                          watcher_iface,
                          "RegisterStatusNotifierHost",
                          g_variant_new ("(s)", manager->host_name),
                          NULL,
                          G_DBUS_CALL_FLAGS_NONE,
                          SNI_CALL_TIMEOUT_MS,
                          manager->cancellable, NULL, NULL);

  g_dbus_connection_call (manager->connection,
                          watcher_iface,
                          WATCHER_OBJECT_PATH,
                          DBUS_PROPS_IFACE,
                          "Get",
                          g_variant_new ("(ss)", watcher_iface, "RegisteredStatusNotifierItems"),
                          G_VARIANT_TYPE ("(v)"),
                          G_DBUS_CALL_FLAGS_NONE,
                          SNI_CALL_TIMEOUT_MS,
                          manager->cancellable,
                          watcher_get_items_cb,
                          manager);
}

static void
kde_watcher_appeared_cb (GDBusConnection *connection,
                         const gchar     *name,
                         const gchar     *name_owner,
                         gpointer         user_data)
{
  connect_to_watcher (SNI_MANAGER (user_data), KDE_WATCHER_IFACE);
}

static void
fdo_watcher_appeared_cb (GDBusConnection *connection,
                         const gchar     *name,
                         const gchar     *name_owner,
                         gpointer         user_data)
{
  connect_to_watcher (SNI_MANAGER (user_data), FDO_WATCHER_IFACE);
}

static void
sni_manager_dispose (GObject *object)
{
  SniManager *manager = SNI_MANAGER (object);

  if (manager->cancellable != NULL)
    {
      g_cancellable_cancel (manager->cancellable);
      g_object_unref (manager->cancellable);
      manager->cancellable = NULL;
    }

  if (manager->kde_watcher_watch_id != 0)
    {
      g_bus_unwatch_name (manager->kde_watcher_watch_id);
      manager->kde_watcher_watch_id = 0;
    }
  if (manager->fdo_watcher_watch_id != 0)
    {
      g_bus_unwatch_name (manager->fdo_watcher_watch_id);
      manager->fdo_watcher_watch_id = 0;
    }
  if (manager->host_name_id != 0)
    {
      g_bus_unown_name (manager->host_name_id);
      manager->host_name_id = 0;
    }

  if (manager->items != NULL)
    {
      g_hash_table_destroy (manager->items);
      manager->items = NULL;
    }

  if (manager->connection != NULL)
    {
      if (manager->kde_watcher_sig_id != 0)
        {
          g_dbus_connection_signal_unsubscribe (manager->connection, manager->kde_watcher_sig_id);
          manager->kde_watcher_sig_id = 0;
        }
      if (manager->fdo_watcher_sig_id != 0)
        {
          g_dbus_connection_signal_unsubscribe (manager->connection, manager->fdo_watcher_sig_id);
          manager->fdo_watcher_sig_id = 0;
        }
    }

  if (manager->watcher != NULL)
    {
      g_object_unref (manager->watcher);
      manager->watcher = NULL;
    }

  if (manager->connection != NULL)
    {
      g_object_unref (manager->connection);
      manager->connection = NULL;
    }

  g_free (manager->host_name);
  manager->host_name = NULL;

  G_OBJECT_CLASS (sni_manager_parent_class)->dispose (object);
}

static void
sni_manager_class_init (SniManagerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sni_manager_dispose;

  manager_signals[ICON_ADDED] =
    g_signal_new ("icon-added",
                  G_OBJECT_CLASS_TYPE (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SniManagerClass, icon_added),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__OBJECT,
                  G_TYPE_NONE, 1,
                  GTK_TYPE_WIDGET);

  manager_signals[ICON_REMOVED] =
    g_signal_new ("icon-removed",
                  G_OBJECT_CLASS_TYPE (klass),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SniManagerClass, icon_removed),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__OBJECT,
                  G_TYPE_NONE, 1,
                  GTK_TYPE_WIDGET);
}

static void
sni_manager_init (SniManager *manager)
{
  manager->icon_size = SNI_DEFAULT_ICON_SIZE;
  manager->cancellable = g_cancellable_new ();
  manager->items = g_hash_table_new_full (g_str_hash, g_str_equal,
                                          NULL, sni_item_free);
  manager->host_name = g_strdup_printf ("org.kde.StatusNotifierHost-%d-%u",
                                        (int) getpid (), ++host_counter);
}

SniManager *
sni_manager_new (GDBusConnection *connection)
{
  SniManager *manager;

  g_return_val_if_fail (G_IS_DBUS_CONNECTION (connection), NULL);

  manager = g_object_new (SNI_TYPE_MANAGER, NULL);
  manager->connection = g_object_ref (connection);

  /* Start built-in StatusNotifierWatcher (gracefully yields if another already owns the name). */
  manager->watcher = sni_watcher_new (connection);

  manager->host_name_id = g_bus_own_name_on_connection (
      connection, manager->host_name,
      G_BUS_NAME_OWNER_FLAGS_NONE,
      NULL, NULL, NULL, NULL);

  manager->kde_watcher_sig_id = g_dbus_connection_signal_subscribe (
      connection,
      KDE_WATCHER_IFACE,
      KDE_WATCHER_IFACE,
      NULL,
      WATCHER_OBJECT_PATH,
      NULL,
      G_DBUS_SIGNAL_FLAGS_NONE,
      watcher_signal_cb,
      manager, NULL);

  manager->fdo_watcher_sig_id = g_dbus_connection_signal_subscribe (
      connection,
      FDO_WATCHER_IFACE,
      FDO_WATCHER_IFACE,
      NULL,
      WATCHER_OBJECT_PATH,
      NULL,
      G_DBUS_SIGNAL_FLAGS_NONE,
      watcher_signal_cb,
      manager, NULL);

  manager->kde_watcher_watch_id = g_bus_watch_name_on_connection (
      connection,
      KDE_WATCHER_IFACE,
      G_BUS_NAME_WATCHER_FLAGS_NONE,
      kde_watcher_appeared_cb,
      NULL,
      manager, NULL);

  manager->fdo_watcher_watch_id = g_bus_watch_name_on_connection (
      connection,
      FDO_WATCHER_IFACE,
      G_BUS_NAME_WATCHER_FLAGS_NONE,
      fdo_watcher_appeared_cb,
      NULL,
      manager, NULL);

  return manager;
}

void
sni_manager_set_icon_size (SniManager *manager, gint icon_size)
{
  GHashTableIter iter;
  gpointer value;
  gint clamped;

  g_return_if_fail (SNI_IS_MANAGER (manager));

  clamped = CLAMP (icon_size, 16, 48);
  if (manager->icon_size == clamped)
    return;

  manager->icon_size = clamped;
  if (manager->items != NULL)
    {
      g_hash_table_iter_init (&iter, manager->items);
      while (g_hash_table_iter_next (&iter, NULL, &value))
        sni_item_update_icon ((SniItem *) value);
    }
}

gint
sni_manager_get_icon_size (SniManager *manager)
{
  g_return_val_if_fail (SNI_IS_MANAGER (manager), SNI_DEFAULT_ICON_SIZE);
  return manager->icon_size;
}
