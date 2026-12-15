#include <libgtkhtml/layout/htmlstyle.h>

static void
test_display_change_recreates (void)
{
	HtmlStyle *s1 = html_style_new (NULL);
	HtmlStyle *s2 = html_style_new (NULL);

	s2->display = HTML_DISPLAY_NONE;
	g_assert_cmpint (s1->display, !=, s2->display);
	g_assert_cmpint (html_style_compare (s1, s2), ==, HTML_STYLE_CHANGE_RECREATE);
	html_style_unref (s1);
	html_style_unref (s2);
}

static void
test_equal_styles_change_nothing (void)
{
	HtmlStyle *s1 = html_style_new (NULL);
	HtmlStyle *s2 = html_style_new (NULL);

	g_assert_cmpint (html_style_compare (s1, s2), ==, HTML_STYLE_CHANGE_NONE);
	html_style_unref (s1);
	html_style_unref (s2);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/style-compare/display-change-recreates", test_display_change_recreates);
	g_test_add_func ("/style-compare/equal-styles-change-nothing", test_equal_styles_change_nothing);
	return g_test_run ();
}
