#include "helpers/test-document.h"

#include <string.h>
#include <libgtkhtml/css/cssparser.h>

/* Returns whether the style sheet hides the document's paragraph. */
static gboolean
hides_paragraph (const gchar *sheet)
{
	gchar *html = g_strdup_printf ("<html><head><style>%s</style></head><body><p>text</p></body></html>", sheet);
	HtmlDocument *document = test_document_new (html);
	gboolean hidden = test_document_find (document, "p", 0)->style->display == HTML_DISPLAY_NONE;

	g_object_unref (document);
	g_free (html);
	return hidden;
}

static void
test_quote_of_other_kind_in_string (void)
{
	g_assert_true (hides_paragraph ("p { font-family: \"Bob's Font\"; display: none }"));
}

static void
test_double_slash_is_not_comment (void)
{
	g_assert_true (hides_paragraph ("p { background-image: url(http://example.invalid/a.png); display: none }"));
}

static void
test_at_sign_without_name (void)
{
	g_assert_true (hides_paragraph ("@ {} p { display: none }"));
}

static void
test_unfinished_list_drops_declaration (void)
{
	g_assert_true (hides_paragraph ("p { display: none; font-family: serif, }"));
}

static void
test_unterminated_comment_ends_sheet (void)
{
	const gchar text[] = "p { display: none } /* to the end";
	/* Exactly the sheet's bytes, so that a read past the end is outside the allocation */
	gchar *sheet = g_memdup2 (text, strlen (text));
	CssStylesheet *stylesheet = css_parser_parse_stylesheet (sheet, strlen (text));

	g_assert_cmpuint (g_slist_length (stylesheet->stat), ==, 1);
	css_stylesheet_destroy (stylesheet);
	g_free (sheet);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/css-parser/quote-of-other-kind-in-string", test_quote_of_other_kind_in_string);
	g_test_add_func ("/css-parser/double-slash-is-not-comment", test_double_slash_is_not_comment);
	g_test_add_func ("/css-parser/at-sign-without-name", test_at_sign_without_name);
	g_test_add_func ("/css-parser/unfinished-list-drops-declaration", test_unfinished_list_drops_declaration);
	g_test_add_func ("/css-parser/unterminated-comment-ends-sheet", test_unterminated_comment_ends_sheet);
	return g_test_run ();
}
