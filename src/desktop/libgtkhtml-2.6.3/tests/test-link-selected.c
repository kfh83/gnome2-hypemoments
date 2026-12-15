#include "helpers/test-document.h"

#include <atk/atk.h>
#include <libgtkhtml/dom/core/dom-element.h>

static gint selected_index = -1;

static void
on_link_selected (AtkObject *object, gint index, gpointer data)
{
	selected_index = index;
}

static void
on_focus (AtkObject *object)
{
	if (g_signal_lookup ("link-selected", G_OBJECT_TYPE (object)) != 0 &&
	    !g_signal_handler_find (object, G_SIGNAL_MATCH_FUNC, 0, 0, NULL, on_link_selected, NULL))
		g_signal_connect (object, "link-selected", G_CALLBACK (on_link_selected), NULL);
}

static void
test_index_counts_links_in_paragraph (void)
{
	HtmlDocument *document = test_document_new ("<html><body><p><a href=\"a\">one</a> and <a href=\"b\">two</a> and <a href=\"c\">three</a></p></body></html>");
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *view = html_view_new ();

	html_view_set_document (HTML_VIEW (view), document);
	gtk_container_add (GTK_CONTAINER (window), view);
	gtk_widget_show_all (window);
	gtk_widget_get_accessible (view);
	G_GNUC_BEGIN_IGNORE_DEPRECATIONS
	atk_add_focus_tracker (on_focus);
	G_GNUC_END_IGNORE_DEPRECATIONS
	gtk_window_present (GTK_WINDOW (window));
	test_run_pending_events ();

	html_document_update_focus_element (document, DOM_ELEMENT (test_document_find (document, "a", 2)));
	gtk_widget_grab_focus (view);
	test_run_pending_events ();

	g_assert_true (GTK_WIDGET_HAS_FOCUS (view));
	g_assert_cmpint (selected_index, ==, 2);
	gtk_widget_destroy (window);
	g_object_unref (document);
}

int
main (int argc, char **argv)
{
	/* The view only creates its accessible objects when a GTK accessibility module is loaded. */
	g_setenv ("GTK_MODULES", "gail", TRUE);
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/link-selected/index-counts-links-in-paragraph", test_index_counts_links_in_paragraph);
	return g_test_run ();
}
