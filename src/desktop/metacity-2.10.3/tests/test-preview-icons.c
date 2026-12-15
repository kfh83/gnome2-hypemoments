#include <config.h>
#include "common.h"
#include "preview-widget.h"

static void
check_icon (GdkPixbuf *icon, gint32 width, gint32 height)
{
	g_assert_nonnull (icon);
	g_assert_cmpint (gdk_pixbuf_get_width (icon), ==, width);
	g_assert_cmpint (gdk_pixbuf_get_height (icon), ==, height);
	g_assert_true (gdk_pixbuf_get_has_alpha (icon));
}

static void
test_icons_have_their_sizes (void)
{
	check_icon (meta_preview_get_icon (), META_ICON_WIDTH, META_ICON_HEIGHT);
	check_icon (meta_preview_get_mini_icon (), META_MINI_ICON_WIDTH, META_MINI_ICON_HEIGHT);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/preview/icons-have-their-sizes", test_icons_have_their_sizes);

	return g_test_run ();
}
