#include <config.h>
#include <glib.h>
#include <gtk/gtk.h>
#include "games-clock.h"
#include "games-frame.h"
#include "games-gridframe.h"
#include "games-preimage.h"

int
main (int argc, char **argv)
{
	GtkWidget *clock_w;
	GtkWidget *frame;
	GtkWidget *grid;
	GamesPreimage *img;
	GdkPixbuf *pb;
	GError *err = NULL;
	char *svg_path;

	gtk_init (&argc, &argv);

	/* Exercise libgames-support widgets */
	clock_w = games_clock_new ();
	g_assert_nonnull (clock_w);
	games_clock_set_seconds (GAMES_CLOCK (clock_w), 42);
	g_assert_cmpint (games_clock_get_seconds (GAMES_CLOCK (clock_w)), ==, 42);
	g_object_ref_sink (clock_w);
	gtk_object_destroy (GTK_OBJECT (clock_w));
	g_object_unref (clock_w);

	frame = games_frame_new ("Score");
	g_assert_nonnull (frame);
	g_object_ref_sink (frame);
	gtk_object_destroy (GTK_OBJECT (frame));
	g_object_unref (frame);

	grid = games_grid_frame_new (4, 4);
	g_assert_nonnull (grid);
	g_object_ref_sink (grid);
	gtk_object_destroy (GTK_OBJECT (grid));
	g_object_unref (grid);

	/* Exercise GamesPreimage SVG rendering through modern librsvg */
	svg_path = g_build_filename (SRCDIR, "libgames-support", "paris.svg", NULL);
	img = games_preimage_new_from_file (svg_path, &err);
	g_assert_no_error (err);
	g_assert_nonnull (img);
	pb = games_preimage_render (img, 64, 64, &err);
	g_assert_no_error (err);
	g_assert_nonnull (pb);
	g_assert_cmpint (gdk_pixbuf_get_width (pb), ==, 64);
	g_assert_cmpint (gdk_pixbuf_get_height (pb), ==, 64);
	g_object_unref (pb);
	g_object_unref (img);
	g_free (svg_path);

	return 0;
}
