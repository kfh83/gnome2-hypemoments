#include <config.h>
#include <gtk/gtk.h>
#include "gtkgs.h"
#include "gtkchecklist.h"
#include "ggv-recent.h"

int
main (int argc, char **argv)
{
	GtkWidget *cl;
	GList *items;
	gchar *uri;

	gtk_init (&argc, &argv);

	g_assert (gtk_gs_get_type () != G_TYPE_INVALID);
	cl = gtk_check_list_new ();
	g_assert (GTK_IS_CHECK_LIST (cl));
	g_object_ref_sink (cl);
	g_object_unref (cl);

	ggv_recent_init ();
	uri = g_strdup ("file:///tmp/ggv-test-doc.ps");
	ggv_recent_add_uri (uri);
	items = ggv_recent_get_items ();
	g_assert (items != NULL);
	g_assert_cmpstr (gtk_recent_info_get_uri ((GtkRecentInfo *) items->data), ==, uri);
	g_list_free_full (items, (GDestroyNotify) gtk_recent_info_unref);
	g_free (uri);

	return 0;
}
