#include <libgtkhtml/graphics/htmlimagefactory.h>

static HtmlStream *requested_stream;

static void
on_cancel (HtmlStream *stream, gpointer user_data, gpointer cancel_data)
{
}

static void
on_request_image (HtmlImageFactory *factory, const gchar *url, HtmlStream *stream, gpointer data)
{
	html_stream_set_cancel_func (stream, on_cancel, NULL);
	requested_stream = stream;
}

static void
test_stream_destroyed_first (void)
{
	HtmlImageFactory *factory = html_image_factory_new ();
	HtmlImage *image;

	g_signal_connect (factory, "request_image", G_CALLBACK (on_request_image), NULL);
	image = html_image_factory_get_image (factory, "a.png");
	g_assert_nonnull (requested_stream);

	html_stream_destroy (requested_stream);
	g_assert_null (image->stream);
	g_object_unref (image);
	g_object_unref (factory);
}

static void
test_image_destroyed_first (void)
{
	HtmlImageFactory *factory = html_image_factory_new ();
	HtmlImage *image;
	HtmlStream *stream;

	g_signal_connect (factory, "request_image", G_CALLBACK (on_request_image), NULL);
	image = html_image_factory_get_image (factory, "a.png");
	stream = g_object_ref (requested_stream);

	g_object_unref (image);
	g_assert_null (stream->user_data);
	g_object_unref (stream);
	g_object_unref (factory);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/image-stream/stream-destroyed-first", test_stream_destroyed_first);
	g_test_add_func ("/image-stream/image-destroyed-first", test_image_destroyed_first);
	return g_test_run ();
}
