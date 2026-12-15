#include <config.h>
#include <glib.h>
#include <magnifier/GNOME_Magnifier.h>

int
main (void)
{
	GNOME_Magnifier_RectBounds bounds = { 0, 0, 640, 480 };
	g_assert_cmpint (bounds.x2 - bounds.x1, ==, 640);
	g_assert_cmpint (bounds.y2 - bounds.y1, ==, 480);
	g_assert_nonnull (TC_GNOME_Magnifier_RectBounds);
	return 0;
}
