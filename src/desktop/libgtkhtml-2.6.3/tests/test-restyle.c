#include "helpers/test-document.h"

#include <libgtkhtml/layout/htmlboxblock.h>
#include <libgtkhtml/layout/htmlboxinline.h>

static void
test_display_change_rebuilds_box (void)
{
	HtmlDocument *document = test_document_new ("<html><head><style>a:hover { display: block }</style></head>"
						    "<body><p><a href=\"x\">link</a></p></body></html>");
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *view = html_view_new ();
	DomNode *link = test_document_find (document, "a", 0);

	html_view_set_document (HTML_VIEW (view), document);
	gtk_container_add (GTK_CONTAINER (window), view);
	gtk_widget_show_all (window);
	test_run_pending_events ();
	g_assert_true (HTML_IS_BOX_INLINE (html_view_find_layout_box (HTML_VIEW (view), link, FALSE)));

	html_document_update_hover_node (document, link);
	test_run_pending_events ();

	g_assert_true (HTML_IS_BOX_BLOCK (html_view_find_layout_box (HTML_VIEW (view), link, FALSE)));
	gtk_widget_destroy (window);
	g_object_unref (document);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/restyle/display-change-rebuilds-box", test_display_change_rebuilds_box);
	return g_test_run ();
}
