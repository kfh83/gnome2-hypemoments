#ifndef QUOTES_H
#define QUOTES_H

#include <glib.h>

G_BEGIN_DECLS

typedef struct {
	char *symbol;
	double price;
	double change;
	double percent;
} Quote;

typedef struct Quotes Quotes;

/* Receives the quotes in the order of the symbols, without the ones that failed. When none arrived, count is 0. The
 * request is over when this is called and must not be canceled any more.
 */
typedef void (*QuotesCallback) (const Quote *quotes, gsize count, gpointer data);

/* Asks Yahoo for the prices of the symbols, which a plus sign separates. */
Quotes *quotes_request (const char *symbols, QuotesCallback callback, gpointer data);
void quotes_cancel (Quotes *quotes);

/* Reads Yahoo's answer about one symbol. The caller frees the symbol in the quote. */
gboolean quote_parse (const char *text, gsize length, Quote *quote);

G_END_DECLS

#endif
