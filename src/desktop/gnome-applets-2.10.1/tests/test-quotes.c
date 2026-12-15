/* Stock quotes, read from files in place of the quote service */

#include <config.h>

#include <string.h>
#include <libgnomevfs/gnome-vfs.h>

#include "quotes.h"

#define QUERY "?range=1d&interval=1d"

static const char answer[] = "{\"chart\": {\"result\": [{\"meta\": {\"symbol\": \"AAA\", \"regularMarketPrice\": 110, "
                             "\"chartPreviousClose\": 100}}], \"error\": null}}";

static void
test_parse (void)
{
	static const char older[] = "{\"chart\": {\"result\": [{\"meta\": {\"regularMarketPrice\": 90, \"previousClose\": 100}}]}}";
	static const char zero[] = "{\"chart\": {\"result\": [{\"meta\": {\"regularMarketPrice\": 5, \"previousClose\": 0}}]}}";
	Quote quote = { 0 };

	g_assert_true (quote_parse (answer, sizeof answer - 1, &quote));
	g_assert_cmpstr (quote.symbol, ==, "AAA");
	g_assert_cmpfloat (quote.price, ==, 110);
	g_assert_cmpfloat (quote.change, ==, 10);
	g_assert_cmpfloat (quote.percent, ==, 10);
	g_free (quote.symbol);

	/* Without chartPreviousClose, previousClose counts. */
	g_assert_true (quote_parse (older, sizeof older - 1, &quote));
	g_assert_cmpstr (quote.symbol, ==, "");
	g_assert_cmpfloat (quote.change, ==, -10);
	g_assert_cmpfloat (quote.percent, ==, -10);
	g_free (quote.symbol);

	g_assert_true (quote_parse (zero, sizeof zero - 1, &quote));
	g_assert_cmpfloat (quote.percent, ==, 0);
	g_free (quote.symbol);
}

static void
test_invalid (void)
{
	static const char *const answers[] = {
		"",
		"[1]",
		"{\"chart\": {\"result\": null, \"error\": {\"code\": \"Not Found\"}}}",
		"{\"chart\": {\"result\": [{\"meta\": {\"regularMarketPrice\": 1}}]}}",
		"{\"chart\": {\"result\": [{\"meta\": {\"regularMarketPrice\": \"1\", \"previousClose\": 1}}]}}",
	};
	gsize i;

	for (i = 0; i < G_N_ELEMENTS (answers); i++) {
		Quote quote = { 0 };

		g_assert_false (quote_parse (answers[i], strlen (answers[i]), &quote));
		g_assert_null (quote.symbol);
	}
}

static GMainLoop *loop;

static void
received (const Quote *quotes, gsize count, gpointer data)
{
	/* Only the symbol with a file arrives. */
	g_assert_cmpuint (count, ==, 1);
	g_assert_cmpstr (quotes[0].symbol, ==, "AAA");
	g_assert_cmpfloat (quotes[0].price, ==, 110);
	*(gboolean *) data = TRUE;
	g_main_loop_quit (loop);
}

static void
test_request (void)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	g_autofree char *file = g_build_filename (folder, "AAA" QUERY, NULL);
	g_autofree char *address = g_strconcat ("file://", folder, "/", NULL);
	gboolean done = FALSE;

	g_assert_true (g_file_set_contents (file, answer, -1, NULL));
	g_setenv ("TEST_QUOTES_ADDRESS", address, TRUE);

	/* Empty names between the separators are skipped. */
	g_assert_nonnull (quotes_request ("AAA++BBB+", received, &done));
	g_main_loop_run (loop);
	g_assert_true (done);

	g_assert_null (quotes_request ("+", received, &done));
}

int
main (int argc, char **argv)
{
	gint32 status;
	g_test_init (&argc, &argv, NULL);
	g_assert_true (gnome_vfs_init ());
	loop = g_main_loop_new (NULL, FALSE);
	g_test_add_func ("/quotes/parse", test_parse);
	g_test_add_func ("/quotes/invalid", test_invalid);
	g_test_add_func ("/quotes/request", test_request);
	status = g_test_run ();
	g_main_loop_unref (loop);
	gnome_vfs_shutdown ();
	return status;
}
