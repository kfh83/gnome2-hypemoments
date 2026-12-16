#include <config.h>
#include <stdlib.h>
#include <gtk/gtk.h>
#include <glade/glade.h>
#include <libgnomevfs/gnome-vfs.h>
#include "eog-image.h"
#include "eog-image-list.h"
#include "eog-transform.h"
#include "eog-uri-converter.h"
#include "eog-scroll-view.h"
#include "eog-canvas-pixbuf.h"

int
main (int argc, char **argv)
{
	const char *folder;
	char *glade_path;
	char *png_path;
	char *png_uri;
	GladeXML *xml;
	GdkPixbuf *pixbuf;
	GError *error = NULL;
	EogImage *img;
	EogTransform *trans;
	GtkWidget *view;
	GList *uris = NULL;
	EogImageList *list;

	gtk_init (&argc, &argv);
	g_assert (gnome_vfs_init ());

	/* Verify Glade UI loads cleanly */
	glade_path = g_build_filename (EOG_SOURCE_DIR, "eog.glade", NULL);
	xml = glade_xml_new (glade_path, NULL, NULL);
	g_assert (xml != NULL);
	g_object_unref (xml);
	g_free (glade_path);

	/* Verify image loading, transform, and scroll view */
	folder = g_getenv ("TEST_FOLDER");
	g_assert (folder != NULL);
	png_path = g_build_filename (folder, "sample.png", NULL);
	pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 32, 16);
	gdk_pixbuf_fill (pixbuf, 0x336699ff);
	g_assert (gdk_pixbuf_save (pixbuf, png_path, "png", &error, NULL));
	g_assert_no_error (error);
	g_object_unref (pixbuf);

	png_uri = gnome_vfs_get_uri_from_local_path (png_path);
	g_assert (png_uri != NULL);

	img = eog_image_new (png_uri);
	g_assert (img != NULL);
	g_assert (eog_image_load_sync (img, EOG_IMAGE_LOAD_COMPLETE));

	trans = eog_transform_rotate_new (90);
	g_assert (trans != NULL);
	eog_image_transform (img, trans);
	g_object_unref (trans);

	/* Verify loading a nonexistent file fails cleanly without deadlocking */
	{
		char *missing_path = g_build_filename (folder, "does-not-exist.png", NULL);
		char *missing_uri = gnome_vfs_get_uri_from_local_path (missing_path);
		EogImage *missing = eog_image_new (missing_uri);
		g_assert (!eog_image_load_sync (missing, EOG_IMAGE_LOAD_COMPLETE));
		g_object_unref (missing);
		g_free (missing_uri);
		g_free (missing_path);
	}

	/* Verify loading a truncated PNG fails cleanly instead of asserting on NULL pixbuf */
	{
		static const guint8 truncated_png[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n', 0, 0, 0, 13, 'I', 'H', 'D', 'R' };
		char *bad_path = g_build_filename (folder, "truncated.png", NULL);
		char *bad_uri;
		EogImage *bad;
		g_assert (g_file_set_contents (bad_path, (const char *) truncated_png, sizeof (truncated_png), &error));
		g_assert_no_error (error);
		bad_uri = gnome_vfs_get_uri_from_local_path (bad_path);
		bad = eog_image_new (bad_uri);
		g_assert (!eog_image_load_sync (bad, EOG_IMAGE_LOAD_COMPLETE));
		g_object_unref (bad);
		g_free (bad_uri);
		g_free (bad_path);
	}

	/* Verify EogURIConverter counter-n-digits property getter */
	{
		GnomeVFSURI *base = gnome_vfs_uri_new (png_uri);
		EogURIConverter *conv = eog_uri_converter_new (base, NULL, "%f_%n");
		guint digits = 0;
		g_object_set (conv, "counter-n-digits", 3, NULL);
		g_object_get (conv, "counter-n-digits", &digits, NULL);
		g_assert_cmpuint (digits, ==, 3);
		g_object_unref (conv);
		gnome_vfs_uri_unref (base);
	}

	view = eog_scroll_view_new ();
	g_assert (EOG_IS_SCROLL_VIEW (view));
	eog_scroll_view_set_image (EOG_SCROLL_VIEW (view), img);
	g_object_ref_sink (view);
	gtk_widget_destroy (view);
	g_object_unref (view);
	g_object_unref (img);

	list = eog_image_list_new ();
	uris = g_list_prepend (uris, png_uri);
	eog_image_list_add_files (list, uris);
	g_list_free (uris);
	g_object_unref (list);

	/* Verify EogCanvasPixbuf chains up dispose/finalize so GnomeCanvasGroup destruction terminates */
	{
		GtkWidget *canvas = gnome_canvas_new ();
		GnomeCanvasGroup *root = gnome_canvas_root (GNOME_CANVAS (canvas));
		GnomeCanvasItem *item = gnome_canvas_item_new (root, EOG_TYPE_CANVAS_PIXBUF, NULL);
		g_assert (item != NULL);
		g_object_ref_sink (canvas);
		gtk_widget_destroy (canvas);
		g_assert (root->item_list == NULL);
		g_object_unref (canvas);
	}

	g_free (png_uri);
	g_free (png_path);
	return 0;
}
