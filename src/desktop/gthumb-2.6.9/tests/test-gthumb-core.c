#include <config.h>
#include <gtk/gtk.h>
#include <unistd.h>

#include "gthumb-stock.h"
#include "icons/pixbufs.h"
#include "pixbuf-utils.h"

int
main (int argc, char **argv)
{
	GdkPixbuf *pb;
	GtkIconSet *set;
	char *tmpdir;
	char *png_path;
	GError *err = NULL;

	gtk_init (&argc, &argv);

	/* 1. Verify GResource icons and stock icon factory registration */
	gthumb_stock_init ();

	pb = gdk_pixbuf_new_from_resource (unknown_48_rgba, &err);
	g_assert_no_error (err);
	g_assert_nonnull (pb);
	g_assert_cmpint (gdk_pixbuf_get_width (pb), ==, 47);
	g_assert_cmpint (gdk_pixbuf_get_height (pb), ==, 46);

	set = gtk_icon_factory_lookup_default (GTHUMB_STOCK_SLIDESHOW);
	g_assert_nonnull (set);

	/* 2. Verify pixbuf PNG round-trip via libgthumb */
	tmpdir = g_dir_make_tmp ("gthumb-test-XXXXXX", &err);
	g_assert_no_error (err);
	png_path = g_build_filename (tmpdir, "out.png", NULL);

	g_assert_true (_gdk_pixbuf_save (pb, png_path, "png", &err, NULL));
	g_assert_no_error (err);
	g_object_unref (pb);

	pb = gdk_pixbuf_new_from_file (png_path, &err);
	g_assert_no_error (err);
	g_assert_nonnull (pb);
	g_assert_cmpint (gdk_pixbuf_get_width (pb), ==, 47);
	g_object_unref (pb);

	unlink (png_path);
	rmdir (tmpdir);
	g_free (png_path);
	g_free (tmpdir);

	return 0;
}
