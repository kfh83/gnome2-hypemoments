#ifndef TEST_DOCUMENT_H
#define TEST_DOCUMENT_H

#include <libgtkhtml/gtkhtml.h>
#include <libgtkhtml/dom/core/dom-node.h>

/* Parses html completely into a new document. */
HtmlDocument *test_document_new (const gchar *html);

/* Parses html completely into document, which can have handlers connected first. */
void test_document_write (HtmlDocument *document, const gchar *html);

/* Handles the events already queued, such as the expose and the relayout after showing a view. */
void test_run_pending_events (void);

/* Returns the element named tag at position nth in document order, counted from 0, or NULL. */
DomNode *test_document_find (HtmlDocument *document, const gchar *tag, guint nth);

#endif
