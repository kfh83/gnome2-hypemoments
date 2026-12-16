/* sni-dbusmenu.h
 *
 * Lightweight GTK 2 client for com.canonical.dbusmenu using GDBus.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __SNI_DBUSMENU_H__
#define __SNI_DBUSMENU_H__

#include <gio/gio.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

typedef void (*SniDbusMenuReadyCallback) (GtkMenu  *menu,
                                          gpointer  user_data);

/* Asynchronously fetch the com.canonical.dbusmenu tree and invoke @callback
 * with a floating GtkMenu (or NULL on failure). */
void sni_dbusmenu_fetch (GDBusConnection          *connection,
                         const gchar              *bus_name,
                         const gchar              *object_path,
                         SniDbusMenuReadyCallback  callback,
                         gpointer                  user_data);

/* Fetch and pop up a com.canonical.dbusmenu anchored to @anchor_widget. */
void sni_dbusmenu_popup_for_widget (GDBusConnection *connection,
                                    const gchar     *bus_name,
                                    const gchar     *object_path,
                                    GtkWidget       *anchor_widget,
                                    guint            button,
                                    guint32          activate_time);

G_END_DECLS

#endif /* __SNI_DBUSMENU_H__ */
