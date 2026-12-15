#include "helpers/test-document.h"

#include <libgtkhtml/dom/core/dom-characterdata.h>
#include <libgtkhtml/dom/core/dom-document.h>
#include <libgtkhtml/dom/core/dom-text.h>

static HtmlDocument *document;

/* Returns a text node that holds data. */
static DomCharacterData *
new_text (const gchar *data)
{
	DomText *text = dom_Document_createTextNode (document->dom_document, data);
	DomException exc = DOM_NO_EXCEPTION;

	dom_Node_appendChild (test_document_find (document, "body", 0), DOM_NODE (text), &exc);
	g_assert_cmpint (exc, ==, DOM_NO_EXCEPTION);
	return DOM_CHARACTER_DATA (text);
}

static void
check_data (DomCharacterData *cdata, const gchar *expected)
{
	gchar *data = dom_CharacterData__get_data (cdata);

	g_assert_cmpstr (data, ==, expected);
	g_free (data);
}

static void
test_delete_counts_characters (void)
{
	DomCharacterData *cdata = new_text ("äöü-ß€x");

	dom_CharacterData_deleteData (cdata, 1, 2, NULL);
	check_data (cdata, "ä-ß€x");
}

static void
test_delete_past_end_stops_at_end (void)
{
	DomCharacterData *cdata = new_text ("abcdef");

	dom_CharacterData_deleteData (cdata, 4, 100, NULL);
	check_data (cdata, "abcd");
}

static void
test_replace_with_longer_text (void)
{
	DomCharacterData *cdata = new_text ("one two three");

	dom_CharacterData_replaceData (cdata, 4, 3, "zwei und", NULL);
	check_data (cdata, "one zwei und three");
}

static void
test_replace_with_shorter_text (void)
{
	DomCharacterData *cdata = new_text ("ein zwei drei");

	dom_CharacterData_replaceData (cdata, 4, 4, "2", NULL);
	check_data (cdata, "ein 2 drei");
}

static void
test_substring_counts_characters (void)
{
	DomCharacterData *cdata = new_text ("€uro und ¥en");
	gchar *substring = dom_CharacterData_substringData (cdata, 9, 3, NULL);

	g_assert_cmpstr (substring, ==, "¥en");
	g_free (substring);
}

static void
test_offset_past_end_fails (void)
{
	DomCharacterData *cdata = new_text ("äb");
	DomException exc = DOM_NO_EXCEPTION;

	g_assert_null (dom_CharacterData_substringData (cdata, 3, 1, &exc));
	g_assert_cmpint (exc, ==, DOM_INDEX_SIZE_ERR);
}

static void
test_append (void)
{
	DomCharacterData *cdata = new_text ("Grüße");

	dom_CharacterData_appendData (cdata, ", Welt", NULL);
	check_data (cdata, "Grüße, Welt");
}

static void
test_split_text_keeps_head (void)
{
	DomCharacterData *cdata = new_text ("Kopf·Schwanz");
	DomText *tail = dom_Text_splitText (DOM_TEXT (cdata), 5, NULL);

	check_data (cdata, "Kopf·");
	check_data (DOM_CHARACTER_DATA (tail), "Schwanz");
	g_assert_true (dom_Node__get_nextSibling (DOM_NODE (cdata)) == DOM_NODE (tail));
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	document = test_document_new ("<html><body></body></html>");
	g_test_add_func ("/character-data/delete-counts-characters", test_delete_counts_characters);
	g_test_add_func ("/character-data/delete-past-end-stops-at-end", test_delete_past_end_stops_at_end);
	g_test_add_func ("/character-data/replace-with-longer-text", test_replace_with_longer_text);
	g_test_add_func ("/character-data/replace-with-shorter-text", test_replace_with_shorter_text);
	g_test_add_func ("/character-data/substring-counts-characters", test_substring_counts_characters);
	g_test_add_func ("/character-data/offset-past-end-fails", test_offset_past_end_fails);
	g_test_add_func ("/character-data/append", test_append);
	g_test_add_func ("/character-data/split-text-keeps-head", test_split_text_keeps_head);
	int status = g_test_run ();
	g_object_unref (document);
	return status;
}
