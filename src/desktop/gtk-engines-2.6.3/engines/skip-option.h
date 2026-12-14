/* Options of a theme that an engine doesn't know */
#ifndef SKIP_OPTION_H
#define SKIP_OPTION_H

#include <glib.h>

/* Skips an option with its value, so that a theme for a later version of an engine still works. Returns G_TOKEN_NONE, or the
 * token that should have been there. */
guint skip_option (GScanner *scanner);

#endif
