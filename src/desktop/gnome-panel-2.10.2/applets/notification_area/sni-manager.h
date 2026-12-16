/* sni-manager.h
 *
 * StatusNotifierHost manager for gnome-panel's Notification Area applet.
 * Supports org.kde.StatusNotifierItem, org.freedesktop.StatusNotifierItem,
 * and com.canonical.dbusmenu alongside the legacy XEmbed EggTrayManager.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __SNI_MANAGER_H__
#define __SNI_MANAGER_H__

#include <gio/gio.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

#define SNI_TYPE_MANAGER            (sni_manager_get_type ())
#define SNI_MANAGER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SNI_TYPE_MANAGER, SniManager))
#define SNI_IS_MANAGER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SNI_TYPE_MANAGER))

typedef struct _SniManager      SniManager;
typedef struct _SniManagerClass SniManagerClass;

GType       sni_manager_get_type      (void) G_GNUC_CONST;
SniManager *sni_manager_new           (GDBusConnection *connection);
void        sni_manager_set_icon_size (SniManager      *manager,
                                       gint             icon_size);
gint        sni_manager_get_icon_size (SniManager      *manager);

G_END_DECLS

#endif /* __SNI_MANAGER_H__ */
