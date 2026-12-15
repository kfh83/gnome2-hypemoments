#include <aconf.h>
#include <gtk/gtk.h>
#include "gpdf-recent-facade.h"
#include "gpdf-recent-view-toolitem.h"

int
main (int argc, char **argv)
{
	GPdfRecentFacade *facade;
	GtkWidget *toolitem;
	GList *items;
	const char *uri = "file:///tmp/gpdf-test-doc.pdf";

	gtk_init (&argc, &argv);

	facade = g_object_new (GPDF_TYPE_RECENT_FACADE, NULL);
	g_assert (GPDF_IS_RECENT_FACADE (facade));

	gpdf_recent_facade_add_uri (facade, uri);
	items = gpdf_recent_facade_get_items (facade);
	g_assert (items != NULL);
	g_assert_cmpstr (gtk_recent_info_get_uri ((GtkRecentInfo *) items->data), ==, uri);
	g_list_free_full (items, (GDestroyNotify) gtk_recent_info_unref);

	toolitem = GTK_WIDGET (g_object_new (GPDF_TYPE_RECENT_VIEW_TOOLITEM,
					     "stock_id", GTK_STOCK_OPEN,
					     NULL));
	g_assert (GPDF_IS_RECENT_VIEW_TOOLITEM (toolitem));
	gpdf_recent_view_toolitem_set_manager (
		GPDF_RECENT_VIEW_TOOLITEM (toolitem),
		gpdf_recent_facade_get_manager (facade));
	g_object_ref_sink (toolitem);
	g_object_unref (toolitem);
	g_object_unref (facade);

	return 0;
}
