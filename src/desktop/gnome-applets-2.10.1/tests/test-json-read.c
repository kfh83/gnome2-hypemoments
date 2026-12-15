/* Reading members of JSON documents that may have another form than expected */

#include <config.h>

#include "json-read.h"

static JsonParser *
parse (const char *text)
{
	JsonParser *parser = json_parser_new ();

	g_assert_true (json_parser_load_from_data (parser, text, -1, NULL));
	return parser;
}

static JsonObject *
root (JsonParser *parser)
{
	return json_node_get_object (json_parser_get_root (parser));
}

static void
test_types (void)
{
	g_autoptr (JsonParser) parser = parse ("{\"text\": \"a\", \"whole\": 3, \"real\": 2.5, \"list\": [1], \"object\": {}, \"none\": null}");
	JsonObject *object = root (parser);
	double number = 0;

	g_assert_cmpstr (json_read_string (object, "text"), ==, "a");
	g_assert_true (json_read_number (object, "whole", &number));
	g_assert_cmpfloat (number, ==, 3);
	g_assert_true (json_read_number (object, "real", &number));
	g_assert_cmpfloat (number, ==, 2.5);
	g_assert_nonnull (json_read_array (object, "list"));
	g_assert_nonnull (json_read_object (object, "object"));

	/* A member of another type reads as missing. */
	g_assert_null (json_read_string (object, "whole"));
	g_assert_null (json_read_string (object, "none"));
	g_assert_null (json_read_string (object, "object"));
	number = 7;
	g_assert_false (json_read_number (object, "text", &number));
	g_assert_false (json_read_number (object, "none", &number));
	g_assert_false (json_read_number (object, "list", &number));
	g_assert_cmpfloat (number, ==, 7);
	g_assert_null (json_read_array (object, "object"));
	g_assert_null (json_read_object (object, "list"));
	g_assert_null (json_read_object (object, "missing"));
}

static void
test_chain (void)
{
	g_autoptr (JsonParser) parser = parse ("{\"list\": [{\"a\": 1}, 2, null]}");
	JsonArray *list = json_read_array (root (parser), "list");
	double number = 0;

	g_assert_nonnull (json_read_element (list, 0));
	g_assert_null (json_read_element (list, 1));
	g_assert_null (json_read_element (list, 2));
	g_assert_null (json_read_element (list, 3));

	/* A missing step makes every later step missing. */
	g_assert_null (json_read_element (NULL, 0));
	g_assert_null (json_read_object (NULL, "a"));
	g_assert_null (json_read_array (NULL, "a"));
	g_assert_null (json_read_string (NULL, "a"));
	g_assert_false (json_read_number (NULL, "a", &number));
	g_assert_false (json_read_number (json_read_element (list, 1), "a", &number));
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/json-read/types", test_types);
	g_test_add_func ("/json-read/chain", test_chain);
	return g_test_run ();
}
