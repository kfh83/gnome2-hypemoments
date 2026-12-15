#include "helpers/test-document.h"

/* The style sheet hides every paragraph whose lang attribute it matches. */
static gboolean
is_matched (const gchar *lang)
{
	gchar *html = g_strdup_printf ("<html><head><style>p[lang|=en] { display: none }</style></head>"
				       "<body><p lang=\"%s\">text</p></body></html>", lang);
	HtmlDocument *document = test_document_new (html);
	gboolean matched = test_document_find (document, "p", 0)->style->display == HTML_DISPLAY_NONE;

	g_object_unref (document);
	g_free (html);
	return matched;
}

static void
test_dash_match_equal_value (void)
{
	g_assert_true (is_matched ("en"));
}

static void
test_dash_match_prefix_with_hyphen (void)
{
	g_assert_true (is_matched ("en-US"));
}

static void
test_dash_match_rejects_longer_word (void)
{
	g_assert_false (is_matched ("english"));
}

static void
test_dash_match_rejects_other_prefix (void)
{
	g_assert_false (is_matched ("de-en"));
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/attribute-selector/dash-match-equal-value", test_dash_match_equal_value);
	g_test_add_func ("/attribute-selector/dash-match-prefix-with-hyphen", test_dash_match_prefix_with_hyphen);
	g_test_add_func ("/attribute-selector/dash-match-rejects-longer-word", test_dash_match_rejects_longer_word);
	g_test_add_func ("/attribute-selector/dash-match-rejects-other-prefix", test_dash_match_rejects_other_prefix);
	return g_test_run ();
}
