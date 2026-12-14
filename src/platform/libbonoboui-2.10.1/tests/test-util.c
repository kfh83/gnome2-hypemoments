#include <string.h>
#include <gdk/gdkkeysyms.h>
#include <libbonoboui.h>
#include <bonobo/bonobo-ui-private.h>

static void
test_pixbuf_round_trip (void)
{
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, 3, 2);
	GdkPixbuf *copy;
	char *xml;

	gdk_pixbuf_fill (pixbuf, 0x12f4568a);
	xml = bonobo_ui_util_pixbuf_to_xml (pixbuf);
	copy = bonobo_ui_util_xml_to_pixbuf (xml);

	g_assert_cmpint (gdk_pixbuf_get_width (copy), ==, 3);
	g_assert_cmpint (gdk_pixbuf_get_height (copy), ==, 2);
	g_assert_true (gdk_pixbuf_get_has_alpha (copy));
	g_assert_cmpmem (gdk_pixbuf_get_pixels (copy), 12, gdk_pixbuf_get_pixels (pixbuf), 12);

	g_free (xml);
	g_object_unref (pixbuf);
	g_object_unref (copy);
}

/* Each text has a width or height that the data behind it doesn't cover. */
static void
test_pixbuf_bad_size (void)
{
	static const char *texts[] = {
		"0000000000000000N00000000",
		"ffffffff00000001N00000000",
		"4000000000000001A00000000",
		"8000000000000002A00000000",
		"0000000200000002N00000000",
	};

	for (gsize i = 0; i < G_N_ELEMENTS (texts); i++) {
		g_test_expect_message ("Bonobo", G_LOG_LEVEL_CRITICAL, "*assertion*");
		g_assert_null (bonobo_ui_util_xml_to_pixbuf (texts[i]));
		g_test_assert_expected_messages ();
	}
}

static void
test_accelerators (void)
{
	guint key;
	GdkModifierType mods;
	char *name;

	bonobo_ui_util_accel_parse ("*Control**Shift*s", &key, &mods);
	g_assert_cmpuint (key, ==, GDK_s);
	g_assert_cmpuint (mods, ==, GDK_CONTROL_MASK | GDK_SHIFT_MASK);

	name = bonobo_ui_util_accel_name (key, mods);
	bonobo_ui_util_accel_parse (name, &key, &mods);
	g_assert_cmpuint (key, ==, GDK_s);
	g_assert_cmpuint (mods, ==, GDK_CONTROL_MASK | GDK_SHIFT_MASK);
	g_free (name);

	/* A modifier that doesn't exist is left out. */
	bonobo_ui_util_accel_parse ("*Unknown*q", &key, &mods);
	g_assert_cmpuint (key, ==, GDK_q);
	g_assert_cmpuint (mods, ==, 0);

	bonobo_ui_util_accel_parse ("*Unknown", &key, &mods);
	g_assert_cmpuint (key, ==, 0);
}

/* The image takes over the reference. */
static void
test_image_reference (void)
{
	GtkWidget *image = g_object_ref_sink (gtk_image_new ());
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 4, 4);

	g_object_add_weak_pointer (G_OBJECT (pixbuf), (gpointer *) &pixbuf);
	bonobo_ui_image_set_pixbuf (GTK_IMAGE (image), pixbuf);
	bonobo_ui_image_set_pixbuf (GTK_IMAGE (image), g_object_ref (pixbuf));
	g_assert_true (gtk_image_get_pixbuf (GTK_IMAGE (image)) == pixbuf);

	gtk_widget_destroy (image);
	g_object_unref (image);
	g_assert_null (pixbuf);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	gtk_init (&argc, &argv);
	g_test_add_func ("/util/pixbuf-round-trip", test_pixbuf_round_trip);
	g_test_add_func ("/util/pixbuf-bad-size", test_pixbuf_bad_size);
	g_test_add_func ("/util/accelerators", test_accelerators);
	g_test_add_func ("/util/image-reference", test_image_reference);

	return g_test_run ();
}
