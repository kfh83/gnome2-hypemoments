/* sni-watcher.h
 *
 * Built-in StatusNotifierWatcher implementation for both
 * org.kde.StatusNotifierWatcher and org.freedesktop.StatusNotifierWatcher.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __SNI_WATCHER_H__
#define __SNI_WATCHER_H__

#include <gio/gio.h>

G_BEGIN_DECLS

#define SNI_TYPE_WATCHER            (sni_watcher_get_type ())
#define SNI_WATCHER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SNI_TYPE_WATCHER, SniWatcher))
#define SNI_IS_WATCHER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SNI_TYPE_WATCHER))

typedef struct _SniWatcher      SniWatcher;
typedef struct _SniWatcherClass SniWatcherClass;

GType       sni_watcher_get_type (void) G_GNUC_CONST;
SniWatcher *sni_watcher_new      (GDBusConnection *connection);

G_END_DECLS

#endif /* __SNI_WATCHER_H__ */
