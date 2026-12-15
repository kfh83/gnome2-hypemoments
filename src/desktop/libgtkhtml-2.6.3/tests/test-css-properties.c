#include "helpers/test-document.h"

static HtmlStyle *
paragraph_style (HtmlDocument *document, guint nth)
{
	return test_document_find (document, "p", nth)->style;
}

static void
test_background_none_clears_image (void)
{
	HtmlDocument *document = test_document_new ("<html><head><style>p { background-image: url(a.png) } p.plain { background: none }</style></head>"
						    "<body><p>image</p><p class=\"plain\">none</p></body></html>");

	g_assert_nonnull (paragraph_style (document, 0)->background->image);
	g_assert_null (paragraph_style (document, 1)->background->image);
	g_assert_true (paragraph_style (document, 1)->background->color.transparent);
	g_object_unref (document);
}

static void
test_unknown_text_align_is_ignored (void)
{
	HtmlDocument *document = test_document_new ("<html><head><style>p { text-align: center } p { text-align: bottom }</style></head>"
						    "<body><p>text</p></body></html>");

	g_assert_cmpint (paragraph_style (document, 0)->inherited->text_align, ==, HTML_TEXT_ALIGN_CENTER);
	g_object_unref (document);
}

static void
test_font_family_list (void)
{
	HtmlDocument *document = test_document_new ("<html><head><style>p { font-family: alpha, \"Beta Two\", serif }</style></head>"
						    "<body><p>text</p></body></html>");

	g_assert_cmpstr (paragraph_style (document, 0)->inherited->font_spec->family, ==, "alpha,Beta Two,serif");
	g_object_unref (document);
}

static void
test_block_table_does_not_float (void)
{
	HtmlDocument *document = test_document_new ("<html><head><style>table.block { display: block }</style></head>"
						    "<body><table align=\"left\"><tr><td>a</td></tr></table>"
						    "<table class=\"block\" align=\"left\"><tr><td>b</td></tr></table></body></html>");

	g_assert_cmpint (test_document_find (document, "table", 0)->style->Float, ==, HTML_FLOAT_LEFT);
	g_assert_cmpint (test_document_find (document, "table", 1)->style->Float, ==, HTML_FLOAT_NONE);
	g_object_unref (document);
}

static void
test_size_keywords_scale_parent_size (void)
{
	HtmlDocument *document = test_document_new ("<html><head><style>body { font-size: 20pt } p.big { font-size: x-large } p.larger { font-size: larger }"
						    " p.smaller { font-size: smaller }</style></head>"
						    "<body><p class=\"big\">a</p><p class=\"larger\">b</p><p class=\"smaller\">c</p></body></html>");

	g_assert_cmpfloat (paragraph_style (document, 0)->inherited->font_spec->size, ==, 30);
	g_assert_cmpfloat (paragraph_style (document, 1)->inherited->font_spec->size, ==, 24);
	g_assert_cmpfloat (paragraph_style (document, 2)->inherited->font_spec->size, ==, 16);
	g_object_unref (document);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/css-properties/background-none-clears-image", test_background_none_clears_image);
	g_test_add_func ("/css-properties/unknown-text-align-is-ignored", test_unknown_text_align_is_ignored);
	g_test_add_func ("/css-properties/font-family-list", test_font_family_list);
	g_test_add_func ("/css-properties/block-table-does-not-float", test_block_table_does_not_float);
	g_test_add_func ("/css-properties/size-keywords-scale-parent-size", test_size_keywords_scale_parent_size);
	return g_test_run ();
}
