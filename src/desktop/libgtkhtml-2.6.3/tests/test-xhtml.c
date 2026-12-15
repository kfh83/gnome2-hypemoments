#include "helpers/test-document.h"

#include <libgtkhtml/layout/htmlboxtext.h>
#include <string.h>

static void
title_changed_cb (HtmlDocument *doc, const gchar *title, gpointer user_data)
{
	gchar **out = user_data;

	g_free (*out);
	*out = g_strdup (title);
}

static void
collect_text_boxes (HtmlBox *box, GString *out)
{
	if (box == NULL)
		return;
	if (HTML_IS_BOX_TEXT (box)) {
		gint len = 0;
		gchar *text = html_box_text_get_text (HTML_BOX_TEXT (box), &len);

		if (text != NULL && len > 0)
			g_string_append_len (out, text, len);
	}
	for (HtmlBox *child = box->children; child != NULL; child = child->next)
		collect_text_boxes (child, out);
}

static void
test_xhtml_self_closing_and_entities (void)
{
	const gchar *xhtml =
		"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
		"<html xmlns=\"http://www.w3.org/1999/xhtml\">"
		"<head><title>Help &amp; Docs</title>"
		"<style>div[class~=\"rightbar\"] { color: #123456; }</style>"
		"</head>"
		"<body>"
		"<div class=\"leftbar\"/>"
		"<div class=\"rightbar\"><a name=\"sec1\"/><p id=\"p1\">a &amp; b &lt; c</p></div>"
		"</body></html>";
	HtmlDocument *doc = html_document_new ();
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *view = html_view_new ();
	gchar *title = NULL;
	GString *rendered = g_string_new (NULL);

	g_signal_connect (doc, "title_changed", G_CALLBACK (title_changed_cb), &title);
	html_view_set_document (HTML_VIEW (view), doc);
	gtk_container_add (GTK_CONTAINER (window), view);
	gtk_widget_show_all (window);

	g_assert_true (html_document_open_stream (doc, "application/xhtml+xml"));
	html_document_write_stream (doc, xhtml, 90);
	html_document_write_stream (doc, xhtml + 90, strlen (xhtml) - 90);
	html_document_close_stream (doc);
	test_run_pending_events ();

	DomNode *left = test_document_find (doc, "div", 0);
	DomNode *right = test_document_find (doc, "div", 1);
	g_assert_nonnull (left);
	g_assert_nonnull (right);
	/* Self-closing leftbar must not swallow rightbar as its child. */
	g_assert_true (dom_Node__get_parentNode (left) == dom_Node__get_parentNode (right));

	g_assert_cmpstr (title, ==, "Help & Docs");
	g_assert_nonnull (html_document_find_anchor (doc, "sec1"));
	g_assert_nonnull (html_document_find_anchor (doc, "p1"));

	g_assert_nonnull (right->style);
	g_assert_cmpuint (right->style->inherited->color->red, ==, 0x12);
	g_assert_cmpuint (right->style->inherited->color->green, ==, 0x34);
	g_assert_cmpuint (right->style->inherited->color->blue, ==, 0x56);

	collect_text_boxes (HTML_VIEW (view)->root, rendered);
	g_assert_cmpstr (rendered->str, ==, "a & b < c");

	g_string_free (rendered, TRUE);
	g_free (title);
	gtk_widget_destroy (window);
	g_object_unref (doc);
}

static void
test_xhtml_chunked_style (void)
{
	const gchar *head =
		"<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><style>";
	GString *doc_str = g_string_new (head);
	HtmlDocument *doc = html_document_new ();

	/* Place the color rule directly across a 1024-byte chunk boundary. */
	while (doc_str->len < 1018)
		g_string_append (doc_str, "/*pad*/\n");
	g_string_append (doc_str,
		"p { color: #224466; }</style></head>"
		"<body><p>Styled</p></body></html>");

	g_assert_true (html_document_open_stream (doc, "application/xhtml+xml"));
	for (gsize off = 0; off < doc_str->len; off += 1024) {
		gsize chunk = MIN ((gsize) 1024, doc_str->len - off);
		html_document_write_stream (doc, doc_str->str + off, (gint) chunk);
	}
	html_document_close_stream (doc);

	DomNode *p = test_document_find (doc, "p", 0);
	g_assert_nonnull (p);
	g_assert_nonnull (p->style);
	g_assert_cmpuint (p->style->inherited->color->red, ==, 0x22);
	g_assert_cmpuint (p->style->inherited->color->green, ==, 0x44);
	g_assert_cmpuint (p->style->inherited->color->blue, ==, 0x66);
	g_assert_cmpuint (g_slist_length (doc->stylesheets), ==, 1);

	g_string_free (doc_str, TRUE);
	g_object_unref (doc);
}

static void
test_xhtml_chunked_text_and_title (void)
{
	const gchar *part1 =
		"<html xmlns=\"http://www.w3.org/1999/xhtml\">"
		"<head><title>Help ";
	const gchar *part2 =
		"&amp; Docs</title></head>"
		"<body><p>Hello ";
	const gchar *part3 =
		"world</p></body></html>";
	GString *big = g_string_new ("<html xmlns=\"http://www.w3.org/1999/xhtml\"><body><p>");
	GString *expected = g_string_new (NULL);
	HtmlDocument *doc = html_document_new ();
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *view = html_view_new ();
	gchar *title = NULL;
	GString *rendered = g_string_new (NULL);

	g_signal_connect (doc, "title_changed", G_CALLBACK (title_changed_cb), &title);
	html_view_set_document (HTML_VIEW (view), doc);
	gtk_container_add (GTK_CONTAINER (window), view);
	gtk_widget_show_all (window);

	g_assert_true (html_document_open_stream (doc, "application/xhtml+xml"));
	html_document_write_stream (doc, part1, strlen (part1));
	html_document_write_stream (doc, part2, strlen (part2));
	html_document_write_stream (doc, part3, strlen (part3));
	html_document_close_stream (doc);
	test_run_pending_events ();

	g_assert_cmpstr (title, ==, "Help & Docs");
	collect_text_boxes (HTML_VIEW (view)->root, rendered);
	g_assert_cmpstr (rendered->str, ==, "Hello world");

	/* Now test a text node longer than libxml2's push buffer split across chunks. */
	for (gint i = 0; i < 2000; i++) {
		g_string_append (big, "word ");
		g_string_append (expected, "word ");
	}
	g_string_append (big, "end</p></body></html>");
	g_string_append (expected, "end");

	g_string_truncate (rendered, 0);
	g_assert_true (html_document_open_stream (doc, "application/xhtml+xml"));
	for (gsize off = 0; off < big->len; off += 1024) {
		gsize chunk = MIN ((gsize) 1024, big->len - off);
		html_document_write_stream (doc, big->str + off, (gint) chunk);
	}
	html_document_close_stream (doc);
	test_run_pending_events ();

	collect_text_boxes (HTML_VIEW (view)->root, rendered);
	g_assert_cmpstr (rendered->str, ==, expected->str);

	g_string_free (big, TRUE);
	g_string_free (expected, TRUE);
	g_string_free (rendered, TRUE);
	g_free (title);
	gtk_widget_destroy (window);
	g_object_unref (doc);
}

static void
test_xhtml_empty_anchor_scroll (void)
{
	GString *xhtml = g_string_new ("<html xmlns=\"http://www.w3.org/1999/xhtml\"><body>");
	HtmlDocument *doc = html_document_new ();
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *sw = gtk_scrolled_window_new (NULL, NULL);
	GtkWidget *view = html_view_new ();
	GtkAdjustment *vadj;

	for (gint i = 0; i < 35; i++)
		g_string_append_printf (xhtml, "<p>Spacer paragraph %d</p>", i);
	g_string_append (xhtml, "<a name=\"mid\"/><p>Target section</p>");
	for (gint i = 0; i < 20; i++)
		g_string_append_printf (xhtml, "<p>Tail paragraph %d</p>", i);
	g_string_append (xhtml, "</body></html>");

	gtk_window_set_default_size (GTK_WINDOW (window), 400, 200);
	html_view_set_document (HTML_VIEW (view), doc);
	gtk_container_add (GTK_CONTAINER (sw), view);
	gtk_container_add (GTK_CONTAINER (window), sw);
	gtk_widget_show_all (window);

	g_assert_true (html_document_open_stream (doc, "application/xhtml+xml"));
	html_document_write_stream (doc, xhtml->str, (gint) xhtml->len);
	html_document_close_stream (doc);
	test_run_pending_events ();

	vadj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (sw));
	g_assert_cmpfloat (gtk_adjustment_get_value (vadj), ==, 0.0);

	html_view_jump_to_anchor (HTML_VIEW (view), "mid");
	test_run_pending_events ();
	g_assert_cmpfloat (gtk_adjustment_get_value (vadj), >, 0.0);

	g_string_free (xhtml, TRUE);
	gtk_widget_destroy (window);
	g_object_unref (doc);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/xhtml/self-closing-and-entities", test_xhtml_self_closing_and_entities);
	g_test_add_func ("/xhtml/chunked-style", test_xhtml_chunked_style);
	g_test_add_func ("/xhtml/chunked-text-and-title", test_xhtml_chunked_text_and_title);
	g_test_add_func ("/xhtml/empty-anchor-scroll", test_xhtml_empty_anchor_scroll);
	return g_test_run ();
}
