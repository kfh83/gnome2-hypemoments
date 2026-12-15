#ifndef GPDF_RECENT_VIEW_TOOLITEM_H
#define GPDF_RECENT_VIEW_TOOLITEM_H

#include <glib.h>
#include <gtk/gtk.h>

G_BEGIN_DECLS

#define GPDF_TYPE_RECENT_VIEW_TOOLITEM            (gpdf_recent_view_toolitem_get_type ())
#define GPDF_RECENT_VIEW_TOOLITEM(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), GPDF_TYPE_RECENT_VIEW_TOOLITEM, GPdfRecentViewToolitem))
#define GPDF_RECENT_VIEW_TOOLITEM_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), GPDF_TYPE_RECENT_VIEW_TOOLITEM, GPdfRecentViewToolitemClass))
#define GPDF_IS_RECENT_VIEW_TOOLITEM(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), GPDF_TYPE_RECENT_VIEW_TOOLITEM))
#define GPDF_IS_RECENT_VIEW_TOOLITEM_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), GPDF_TYPE_RECENT_VIEW_TOOLITEM))

typedef struct _GPdfRecentViewToolitem        GPdfRecentViewToolitem;
typedef struct _GPdfRecentViewToolitemClass   GPdfRecentViewToolitemClass;
typedef struct _GPdfRecentViewToolitemPrivate GPdfRecentViewToolitemPrivate;

struct _GPdfRecentViewToolitem {
	GtkMenuToolButton parent;

	GPdfRecentViewToolitemPrivate *priv;
};

struct _GPdfRecentViewToolitemClass {
	GtkMenuToolButtonClass parent_class;

	void (*item_activate) (GPdfRecentViewToolitem *toolitem, const gchar *uri);
};

GType gpdf_recent_view_toolitem_get_type    (void);
void  gpdf_recent_view_toolitem_set_manager (GPdfRecentViewToolitem *toolitem,
                                             GtkRecentManager       *manager);

G_END_DECLS

#endif /* GPDF_RECENT_VIEW_TOOLITEM_H */
