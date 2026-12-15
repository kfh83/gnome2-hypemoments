#include "helpers/test-document.h"

#include <libgtkhtml/dom/traversal/dom-documenttraversal.h>
#include <libgtkhtml/dom/traversal/dom-nodeiterator.h>

static HtmlDocument *document;

static DomNodeIterator *
new_iterator (void)
{
	DomException exc = DOM_NO_EXCEPTION;
	DomNodeIterator *iterator = dom_DocumentTraversal_createNodeIterator (DOM_DOCUMENT_TRAVERSAL (document->dom_document),
		test_document_find (document, "body", 0), DOM_SHOW_ALL, NULL, FALSE, &exc);

	g_assert_cmpint (exc, ==, DOM_NO_EXCEPTION);
	return iterator;
}

/* Removing a node tells every iterator of the document about it. */
static void
remove_paragraph (void)
{
	DomNode *paragraph = test_document_find (document, "p", 0);
	DomException exc = DOM_NO_EXCEPTION;

	g_assert_nonnull (paragraph);
	dom_Node_removeChild (dom_Node__get_parentNode (paragraph), paragraph, &exc);
	g_assert_cmpint (exc, ==, DOM_NO_EXCEPTION);
}

static void
test_detach_leaves_document (void)
{
	DomNodeIterator *iterator = new_iterator ();

	dom_NodeIterator_detach (iterator);
	g_assert_null (document->dom_document->iterators);
	remove_paragraph ();
	g_object_unref (iterator);
}

static void
test_unref_leaves_document (void)
{
	g_object_unref (new_iterator ());
	g_assert_null (document->dom_document->iterators);
	remove_paragraph ();
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	document = test_document_new ("<html><body><p>one</p><p>two</p></body></html>");
	g_test_add_func ("/node-iterator/detach-leaves-document", test_detach_leaves_document);
	g_test_add_func ("/node-iterator/unref-leaves-document", test_unref_leaves_document);
	int status = g_test_run ();
	g_object_unref (document);
	return status;
}
