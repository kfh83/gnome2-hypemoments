/*
 * Mini-Commander Applet
 * Copyright (C) 1998 Oliver Maruhn <oliver@maruhn.com>
 *
 * Author: Oliver Maruhn <oliver@maruhn.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include <config.h>
#include <sys/types.h>
#include <string.h>
#include <stdlib.h>
#include <regex.h>

#include "macro.h"
#include "preferences.h"

/* search for the longest matching prefix */
static MCMacro *
mc_macro_with_prefix (MCData *mc,
		      char   *command)
{
    MCMacro *retval = NULL;
    GSList  *l;
    int      prefix_len_found = 0;

    for (l = mc->preferences.macros; l; l = l->next) {
	MCMacro *macro = l->data;
	int      pattern_len;

	pattern_len = strlen (macro->pattern);

	if (pattern_len > prefix_len_found &&
	    !strncmp (command, macro->pattern, pattern_len) &&
	    (strstr (macro->command, "$1") || (size_t) pattern_len == strlen (command))) {
		/* found a matching prefix;
		 * if macro does not contain "$1" then the prefix has
		 * to to have the same length as the command
		 */
		prefix_len_found = pattern_len;
		retval = macro;
	}
    }

    return retval;
}

int
mc_macro_prefix_len (MCData *mc,
		     char   *command)
{
    MCMacro *macro;

    macro = mc_macro_with_prefix (mc, command);
    if (!macro)
	return 0;

    return strlen (macro->pattern);
}

int
mc_macro_prefix_len_wspace (MCData *mc,
			    char   *command)
{
    char *c_ptr;

    c_ptr = command + mc_macro_prefix_len (mc, command);

    while (*c_ptr != '\0' && *c_ptr == ' ')
	c_ptr++;

    return c_ptr - command;
}

char *
mc_macro_get_prefix (MCData *mc,
		     char   *command)
{
    MCMacro *macro;

    macro = mc_macro_with_prefix (mc, command);
    if (!macro)
	return NULL;

    return macro->pattern;
}

gchar *
mc_macro_expand_command (MCData     *mc,
			 const char *command)
{
    GSList *l;

    for (l = mc->preferences.macros; l; l = l->next) {
	regmatch_t  matches [MC_MAX_NUM_MACRO_PARAMETERS];
	MCMacro    *macro = l->data;
	GString    *expanded;
	const char *p;

	if (regexec (&macro->regex, command, G_N_ELEMENTS (matches), matches, 0) == REG_NOMATCH)
	    continue;

	/* A backslash and a number stand for that part of the match. */
	expanded = g_string_new (NULL);
	for (p = macro->command; *p != '\0'; p++) {
	    if (*p == '\\' && g_ascii_isdigit (p[1])) {
		gchar   *end;
		guint64  number = g_ascii_strtoull (p + 1, &end, 10);

		if (number < G_N_ELEMENTS (matches) && matches [number].rm_so >= 0)
		    g_string_append_len (expanded, command + matches [number].rm_so,
					 matches [number].rm_eo - matches [number].rm_so);
		p = end - 1;
	    } else
		g_string_append_c (expanded, *p);
	}

	if (expanded->len > 0)
	    return g_string_free (expanded, FALSE);
	g_string_free (expanded, TRUE);
	break;
    }

    return g_strdup (command);
}
