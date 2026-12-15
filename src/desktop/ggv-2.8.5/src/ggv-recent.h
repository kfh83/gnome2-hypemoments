#ifndef __GGV_RECENT_H__
#define __GGV_RECENT_H__

#include <gtk/gtk.h>

#define GGV_RECENT_MAX_ENTRIES 5

GtkRecentManager *ggv_recent_get_manager (void);
GtkRecentFilter  *ggv_recent_create_filter (void);
void              ggv_recent_init (void);
void              ggv_recent_add_uri (const gchar *uri);
GList            *ggv_recent_get_items (void);

#endif
