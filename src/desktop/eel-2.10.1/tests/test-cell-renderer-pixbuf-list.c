/* The renderer's "pixbufs" property has the type GValueArray */
#define GLIB_DISABLE_DEPRECATION_WARNINGS
#include <eel/eel-cell-renderer-pixbuf-list.h>
#include <gtk/gtk.h>

static GValueArray *
array_of (GdkPixbuf *pixbuf)
{
	GValueArray *array = g_value_array_new (1);
	GValue value = G_VALUE_INIT;
	g_value_init (&value, GDK_TYPE_PIXBUF);
	g_value_set_object (&value, pixbuf);
	g_value_array_append (array, &value);
	g_value_unset (&value);
	return array;
}

static void
test_clear (void)
{
	GtkCellRenderer *cell = eel_cell_renderer_pixbuf_list_new ();
	g_object_ref_sink (cell);
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 4, 4);
	GValueArray *array = array_of (pixbuf);

	g_object_set (cell, "pixbufs", array, NULL);
	g_object_set (cell, "pixbufs", NULL, NULL);
	GValueArray *read = NULL;
	g_object_get (cell, "pixbufs", &read, NULL);
	g_assert_null (read);

	g_value_array_free (array);
	g_object_unref (pixbuf);
	g_object_unref (cell);
}

static void
test_destroy_releases_pixbufs (void)
{
	GtkCellRenderer *cell = eel_cell_renderer_pixbuf_list_new ();
	g_object_ref_sink (cell);
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 4, 4);
	g_object_add_weak_pointer (G_OBJECT (pixbuf), (gpointer *) &pixbuf);
	GValueArray *array = array_of (pixbuf);

	g_object_set (cell, "pixbufs", array, NULL);
	g_value_array_free (array);
	g_object_unref (pixbuf);
	g_assert_nonnull (pixbuf);
	g_object_unref (cell);
	g_assert_null (pixbuf);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/cell-renderer-pixbuf-list/clear", test_clear);
	g_test_add_func ("/cell-renderer-pixbuf-list/destroy-releases-pixbufs", test_destroy_releases_pixbufs);
	return g_test_run ();
}
