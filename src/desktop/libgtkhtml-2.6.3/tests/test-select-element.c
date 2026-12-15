#include "helpers/test-document.h"

#include <libgtkhtml/dom/core/dom-document.h>
#include <libgtkhtml/dom/html/dom-htmlselectelement.h>
#include <libgtkhtml/dom/html/dom-htmloptionelement.h>

static HtmlDocument *
new_select_document (void)
{
	return test_document_new ("<html><body><select><option>one</option><option>two</option></select></body></html>");
}

/* Returns the label in row of the select's tree model, or NULL when it has no such row. */
static gchar *
row_label (DomHTMLSelectElement *select, gint row)
{
	GtkTreeModel *model = dom_html_select_element_get_tree_model (select);
	GtkTreeIter iter;
	gchar *label = NULL;

	if (gtk_tree_model_iter_nth_child (model, &iter, NULL, row))
		gtk_tree_model_get (model, &iter, 0, &label, -1);
	return label;
}

static void
test_add_before_first_option (void)
{
	HtmlDocument *document = new_select_document ();
	DomHTMLSelectElement *select = DOM_HTML_SELECT_ELEMENT (test_document_find (document, "select", 0));
	DomElement *option = dom_Document_createElement (document->dom_document, "option");
	DomException exc = DOM_NO_EXCEPTION;

	dom_Node_appendChild (DOM_NODE (option), DOM_NODE (dom_Document_createTextNode (document->dom_document, "zero")), &exc);
	dom_HTMLSelectElement_add (select, DOM_HTML_ELEMENT (option), DOM_HTML_ELEMENT (test_document_find (document, "option", 0)), &exc);
	g_assert_cmpint (exc, ==, DOM_NO_EXCEPTION);
	dom_html_select_element_update_option_data (select, DOM_HTML_OPTION_ELEMENT (option));

	gchar *label = row_label (select, 0);
	g_assert_cmpstr (label, ==, "zero");
	g_free (label);
	g_object_unref (document);
}

static void
test_remove_option (void)
{
	HtmlDocument *document = new_select_document ();
	DomHTMLSelectElement *select = DOM_HTML_SELECT_ELEMENT (test_document_find (document, "select", 0));

	dom_HTMLSelectElement_remove (select, 0);

	gchar *label = row_label (select, 0);
	g_assert_cmpstr (label, ==, "two");
	g_free (label);
	g_assert_null (row_label (select, 1));
	g_object_unref (document);
}

static void
test_remove_missing_index_does_nothing (void)
{
	HtmlDocument *document = new_select_document ();
	DomHTMLSelectElement *select = DOM_HTML_SELECT_ELEMENT (test_document_find (document, "select", 0));

	dom_HTMLSelectElement_remove (select, 2);
	dom_HTMLSelectElement_remove (select, -1);

	gchar *label = row_label (select, 1);
	g_assert_cmpstr (label, ==, "two");
	g_free (label);
	g_object_unref (document);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/select-element/add-before-first-option", test_add_before_first_option);
	g_test_add_func ("/select-element/remove-option", test_remove_option);
	g_test_add_func ("/select-element/remove-missing-index-does-nothing", test_remove_missing_index_does_nothing);
	return g_test_run ();
}
