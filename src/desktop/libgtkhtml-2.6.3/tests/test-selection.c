#include "helpers/test-document.h"

#include <libgtkhtml/view/htmlselection.h>

static void
test_removing_selected_node_clears_selection (void)
{
	HtmlDocument *document = test_document_new ("<html><body><p>first</p><p>second</p></body></html>");
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *view = html_view_new ();
	DomNode *paragraph = test_document_find (document, "p", 0);
	DomException exc = DOM_NO_EXCEPTION;

	html_view_set_document (HTML_VIEW (view), document);
	gtk_container_add (GTK_CONTAINER (window), view);
	gtk_widget_show_all (window);
	test_run_pending_events ();
	html_selection_set (HTML_VIEW (view), dom_Node__get_firstChild (paragraph), 0, 3);
	g_assert_nonnull (HTML_VIEW (view)->sel_list);

	dom_Node_removeChild (dom_Node__get_parentNode (paragraph), paragraph, &exc);
	g_assert_cmpint (exc, ==, DOM_NO_EXCEPTION);
	test_run_pending_events ();

	g_assert_null (HTML_VIEW (view)->sel_list);
	gtk_widget_destroy (window);
	g_object_unref (document);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/selection/removing-selected-node-clears-selection", test_removing_selected_node_clears_selection);
	return g_test_run ();
}
