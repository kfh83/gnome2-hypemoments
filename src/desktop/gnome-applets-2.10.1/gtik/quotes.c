#include <config.h>

#include <json-glib/json-glib.h>

#include "download.h"
#include "json-read.h"
#include "quotes.h"

#ifndef QUOTES_ADDRESS
#define QUOTES_ADDRESS "https://query1.finance.yahoo.com/v8/finance/chart/"
#endif

typedef struct {
	Quotes *quotes;
	Download *download;
	Quote quote;
} Request;

struct Quotes {
	Request *requests;
	gsize count;
	gsize pending;
	QuotesCallback callback;
	gpointer data;
};

gboolean
quote_parse (const char *text, gsize length, Quote *quote)
{
	g_autoptr (JsonParser) parser = json_parser_new ();
	JsonNode *root;
	JsonObject *meta;
	double before;

	if (!json_parser_load_from_data (parser, text, (gssize) length, NULL))
		return FALSE;

	root = json_parser_get_root (parser);
	if (!root || !JSON_NODE_HOLDS_OBJECT (root))
		return FALSE;

	meta = json_read_object (json_read_element (json_read_array (json_read_object (json_node_get_object (root), "chart"),
	                                                             "result"), 0),
	                         "meta");
	if (!json_read_number (meta, "regularMarketPrice", &quote->price)
	    || !(json_read_number (meta, "chartPreviousClose", &before)
	         || json_read_number (meta, "previousClose", &before)))
		return FALSE;

	quote->symbol = g_strdup (json_read_string (meta, "symbol") ? json_read_string (meta, "symbol") : "");
	quote->change = quote->price - before;
	quote->percent = before != 0 ? quote->change / before * 100 : 0;
	return TRUE;
}

static void
free_quotes (Quotes *quotes)
{
	for (gsize i = 0; i < quotes->count; i++)
		g_free (quotes->requests[i].quote.symbol);
	g_free (quotes->requests);
	g_free (quotes);
}

static void
quote_received (const char *contents, gsize length, const char *reason, gpointer data)
{
	Request *request = data;
	Quotes *quotes = request->quotes;
	g_autofree Quote *arrived = NULL;
	gsize count = 0;

	request->download = NULL;
	if (!contents || !quote_parse (contents, length, &request->quote))
		g_clear_pointer (&request->quote.symbol, g_free);

	quotes->pending--;
	if (quotes->pending)
		return;

	arrived = g_new (Quote, quotes->count);
	for (gsize i = 0; i < quotes->count; i++)
		if (quotes->requests[i].quote.symbol)
			arrived[count++] = quotes->requests[i].quote;

	quotes->callback (arrived, count, quotes->data);
	free_quotes (quotes);
}

Quotes *
quotes_request (const char *symbols, QuotesCallback callback, gpointer data)
{
	g_auto (GStrv) names = g_strsplit (symbols, "+", -1);
	Quotes *quotes = g_new0 (Quotes, 1);

	quotes->requests = g_new0 (Request, g_strv_length (names));
	quotes->callback = callback;
	quotes->data = data;

	for (gsize i = 0; names[i]; i++) {
		g_autofree char *name = NULL, *address = NULL;
		Request *request = &quotes->requests[quotes->count];

		if (!*names[i])
			continue;

		name = g_uri_escape_string (names[i], NULL, FALSE);
		address = g_strconcat (QUOTES_ADDRESS, name, "?range=1d&interval=1d", NULL);
		request->quotes = quotes;
		request->download = download_start (address, quote_received, request);
		quotes->count++;
		quotes->pending++;
	}

	if (!quotes->count) {
		free_quotes (quotes);
		return NULL;
	}

	return quotes;
}

void
quotes_cancel (Quotes *quotes)
{
	for (gsize i = 0; i < quotes->count; i++)
		if (quotes->requests[i].download)
			download_cancel (quotes->requests[i].download);
	free_quotes (quotes);
}
