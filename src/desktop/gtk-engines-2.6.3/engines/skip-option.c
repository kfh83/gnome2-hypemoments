#include "skip-option.h"

/* Skips to the end of a group whose opening bracket was just read. */
static guint
skip_group (GScanner *scanner)
{
	guint depth = 1;

	while (depth > 0) {
		switch ((guint) g_scanner_get_next_token (scanner)) {
		case G_TOKEN_LEFT_CURLY:
		case G_TOKEN_LEFT_BRACE:
		case G_TOKEN_LEFT_PAREN:
			depth++;
			break;
		case G_TOKEN_RIGHT_CURLY:
		case G_TOKEN_RIGHT_BRACE:
		case G_TOKEN_RIGHT_PAREN:
			depth--;
			break;
		case G_TOKEN_EOF:
		case G_TOKEN_ERROR:
			return G_TOKEN_RIGHT_CURLY;
		default:
			break;
		}
	}
	return G_TOKEN_NONE;
}

static guint
skip_value (GScanner *scanner)
{
	guint token = g_scanner_get_next_token (scanner);

	/* A negative number or a named color */
	if (token == '-' || token == '@')
		token = g_scanner_get_next_token (scanner);

	switch (token) {
	case G_TOKEN_LEFT_CURLY:
		return skip_group (scanner);
	case G_TOKEN_IDENTIFIER:
		/* A color expression, such as shade (1.2, @color) */
		if ((guint) g_scanner_peek_next_token (scanner) == G_TOKEN_LEFT_PAREN) {
			g_scanner_get_next_token (scanner);
			return skip_group (scanner);
		}
		return G_TOKEN_NONE;
	case G_TOKEN_INT:
	case G_TOKEN_FLOAT:
	case G_TOKEN_STRING:
		return G_TOKEN_NONE;
	default:
		/* The words of the engine and of GTK have numbers above the ones of GLib. */
		return token > G_TOKEN_LAST ? G_TOKEN_NONE : G_TOKEN_STRING;
	}
}

guint
skip_option (GScanner *scanner)
{
	guint token = g_scanner_get_next_token (scanner);

	if (token != G_TOKEN_IDENTIFIER)
		return G_TOKEN_RIGHT_CURLY;

	token = g_scanner_get_next_token (scanner);
	if (token == G_TOKEN_LEFT_CURLY)
		return skip_group (scanner);
	if (token == G_TOKEN_LEFT_BRACE) {
		token = skip_group (scanner);
		if (token != G_TOKEN_NONE)
			return token;
		token = g_scanner_get_next_token (scanner);
	}
	if (token != G_TOKEN_EQUAL_SIGN)
		return G_TOKEN_EQUAL_SIGN;
	return skip_value (scanner);
}
