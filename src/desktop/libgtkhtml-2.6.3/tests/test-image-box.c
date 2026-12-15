#include "helpers/test-document.h"

#include <libgtkhtml/layout/html/htmlboximage.h>

/* Answers every request with a 40 by 20 picture */
static void
on_request_url (HtmlDocument *document, const gchar *url, HtmlStream *stream, gpointer data)
{
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 40, 20);
	gchar *buffer;
	gsize size;

	gdk_pixbuf_fill (pixbuf, 0x336699ff);
	g_assert_true (gdk_pixbuf_save_to_buffer (pixbuf, &buffer, &size, "png", NULL, NULL));
	html_stream_write (stream, buffer, size);
	html_stream_close (stream);
	g_free (buffer);
	g_object_unref (pixbuf);
}

static void
test_max_width_keeps_aspect_ratio (void)
{
	HtmlDocument *document = html_document_new ();
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *view = html_view_new ();

	g_signal_connect (document, "request_url", G_CALLBACK (on_request_url), NULL);
	test_document_write (document, "<html><head><style>img { max-width: 20px }</style></head><body><p><img src=\"a.png\"></p></body></html>");
	html_view_set_document (HTML_VIEW (view), document);
	gtk_container_add (GTK_CONTAINER (window), view);
	gtk_widget_show_all (window);
	test_run_pending_events ();

	HtmlBoxImage *image = HTML_BOX_IMAGE (html_view_find_layout_box (HTML_VIEW (view), test_document_find (document, "img", 0), FALSE));
	g_assert_cmpint (image->content_width, ==, 20);
	g_assert_cmpint (image->content_height, ==, 10);
	gtk_widget_destroy (window);
	g_object_unref (document);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/image-box/max-width-keeps-aspect-ratio", test_max_width_keeps_aspect_ratio);
	return g_test_run ();
}
