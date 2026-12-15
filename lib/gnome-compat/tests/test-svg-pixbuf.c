/* Compares each loader with the librsvg function it replaces, which stays the reference while librsvg ships it. */
#define RSVG_DISABLE_DEPRECATION_WARNINGS
#include <gnome-compat/svg-pixbuf.h>
#include <librsvg/rsvg.h>
#include <string.h>

static const char *const inputs[] = {
	"centimeters", "empty-viewbox", "ems", "fractional", "inches", "millimeters", "no-size", "percent-height",
	"percent-viewbox", "percent-width-ems", "picas", "pixels", "points",
};
static const double zooms[] = { 0.1, 0.33, 0.5, 1.0, 1.37, 2.0, 4.5 };
static const gint32 maximums[] = { 1, 7, 16, 24, 48, 96, 1000 };

static char *
input_path (gsize index)
{
	char *name = g_strconcat (inputs[index], ".svg", NULL);
	char *path = g_test_build_filename (G_TEST_DIST, "svg", name, NULL);
	g_free (name);
	return path;
}

static void
assert_same (GdkPixbuf *expected, GdkPixbuf *actual, const char *what)
{
	g_assert_nonnull (expected);
	g_assert_nonnull (actual);
	gint32 width = gdk_pixbuf_get_width (expected);
	gint32 height = gdk_pixbuf_get_height (expected);
	if (gdk_pixbuf_get_width (actual) != width || gdk_pixbuf_get_height (actual) != height)
		g_error ("%s: size %dx%d instead of %dx%d", what, gdk_pixbuf_get_width (actual),
			 gdk_pixbuf_get_height (actual), width, height);
	g_assert_cmpint (gdk_pixbuf_get_n_channels (actual), ==, gdk_pixbuf_get_n_channels (expected));
	gsize row_bytes = (gsize) width * gdk_pixbuf_get_n_channels (expected);
	for (gint32 y = 0; y < height; y++) {
		const guint8 *expected_row = gdk_pixbuf_read_pixels (expected) + (gsize) y * gdk_pixbuf_get_rowstride (expected);
		const guint8 *actual_row = gdk_pixbuf_read_pixels (actual) + (gsize) y * gdk_pixbuf_get_rowstride (actual);
		if (memcmp (expected_row, actual_row, row_bytes) != 0)
			g_error ("%s: row %d differs", what, y);
	}
	g_object_unref (expected);
	g_object_unref (actual);
}

static void
test_natural_size (void)
{
	for (gsize i = 0; i < G_N_ELEMENTS (inputs); i++) {
		char *path = input_path (i);
		assert_same (rsvg_pixbuf_from_file (path, NULL), gnome_compat_svg_load (path, NULL), path);
		g_free (path);
	}
}

static void
test_max_size (void)
{
	for (gsize i = 0; i < G_N_ELEMENTS (inputs); i++) {
		char *path = input_path (i);
		for (gsize w = 0; w < G_N_ELEMENTS (maximums); w++) {
			for (gsize h = 0; h < G_N_ELEMENTS (maximums); h++) {
				char *what = g_strdup_printf ("%s at most %dx%d", path, maximums[w], maximums[h]);
				assert_same (rsvg_pixbuf_from_file_at_max_size (path, maximums[w], maximums[h], NULL),
					     gnome_compat_svg_load_at_max_size (path, maximums[w], maximums[h], NULL), what);
				g_free (what);
			}
		}
		g_free (path);
	}
}

static void
test_zoom_with_max (void)
{
	for (gsize i = 0; i < G_N_ELEMENTS (inputs); i++) {
		char *path = input_path (i);
		for (gsize x = 0; x < G_N_ELEMENTS (zooms); x++) {
			for (gsize y = 0; y < G_N_ELEMENTS (zooms); y++) {
				for (gsize m = 0; m < G_N_ELEMENTS (maximums); m++) {
					char *what = g_strdup_printf ("%s zoomed %gx%g at most %d", path, zooms[x], zooms[y],
								      maximums[m]);
					assert_same (rsvg_pixbuf_from_file_at_zoom_with_max (path, zooms[x], zooms[y], maximums[m],
											     maximums[m], NULL),
						     gnome_compat_svg_load_at_zoom_with_max (path, zooms[x], zooms[y], maximums[m],
											     maximums[m], NULL),
						     what);
					g_free (what);
				}
			}
		}
		g_free (path);
	}
}

static void
test_missing_file (void)
{
	GError *expected_error = NULL;
	GError *error = NULL;

	g_assert_null (rsvg_pixbuf_from_file ("/nonexistent.svg", &expected_error));
	g_assert_null (gnome_compat_svg_load ("/nonexistent.svg", &error));
	g_assert_nonnull (expected_error);
	g_assert_nonnull (error);
	g_error_free (expected_error);
	g_error_free (error);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/svg-pixbuf/natural-size", test_natural_size);
	g_test_add_func ("/svg-pixbuf/max-size", test_max_size);
	g_test_add_func ("/svg-pixbuf/zoom-with-max", test_zoom_with_max);
	g_test_add_func ("/svg-pixbuf/missing-file", test_missing_file);
	return g_test_run ();
}
