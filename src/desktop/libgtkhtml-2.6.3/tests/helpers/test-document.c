#include "test-document.h"

#include <string.h>

void
test_document_write (HtmlDocument *document, const gchar *html)
{
	g_assert_true (html_document_open_stream (document, "text/html"));
	html_document_write_stream (document, html, strlen (html));
	html_document_close_stream (document);
}

HtmlDocument *
test_document_new (const gchar *html)
{
	HtmlDocument *document = html_document_new ();

	test_document_write (document, html);
	return document;
}

static DomNode *
find_in (DomNode *node, const gchar *tag, guint *nth)
{
	for (; node != NULL; node = dom_Node__get_nextSibling (node)) {
		if (node->xmlnode->type == XML_ELEMENT_NODE && g_ascii_strcasecmp ((const gchar *) node->xmlnode->name, tag) == 0) {
			if (*nth == 0)
				return node;
			(*nth)--;
		}

		DomNode *found = find_in (dom_Node__get_firstChild (node), tag, nth);
		if (found != NULL)
			return found;
	}
	return NULL;
}

DomNode *
test_document_find (HtmlDocument *document, const gchar *tag, guint nth)
{
	return find_in (DOM_NODE (dom_Document__get_documentElement (document->dom_document)), tag, &nth);
}

void
test_run_pending_events (void)
{
	while (gtk_events_pending ())
		gtk_main_iteration ();
}
