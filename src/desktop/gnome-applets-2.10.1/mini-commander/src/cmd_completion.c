/*
 * Mini-Commander Applet
 * Copyright (C) 1998, 1999 Oliver Maruhn <oliver@maruhn.com>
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
#include <string.h>

#include <panel-applet.h>

#include "cmd_completion.h"
#include "preferences.h"
#include "macro.h"

static gint
compare_names (gconstpointer a, gconstpointer b)
{
    return strcmp (*(const gchar * const *) a, *(const gchar * const *) b);
}

/* Returns the programs in the folders of PATH, sorted and without duplicates. The list is made on the first call and
 * kept for the life of the applet.
 */
static GPtrArray *
program_names (void)
{
    static GPtrArray *names = NULL;
    const gchar *path;
    gchar **folders;
    guint i, kept;

    if (names)
        return names;

    names = g_ptr_array_new ();
    path = g_getenv ("PATH");
    folders = g_strsplit (path ? path : "", G_SEARCHPATH_SEPARATOR_S, -1);
    for (i = 0; folders[i]; i++) {
        GDir *dir = *folders[i] ? g_dir_open (folders[i], 0, NULL) : NULL;
        const gchar *name;

        if (!dir)
            continue;
        while ((name = g_dir_read_name (dir))) {
            gchar *file = g_build_filename (folders[i], name, NULL);

            if (g_file_test (file, G_FILE_TEST_IS_EXECUTABLE) && !g_file_test (file, G_FILE_TEST_IS_DIR))
                g_ptr_array_add (names, g_strdup (name));
            g_free (file);
        }
        g_dir_close (dir);
    }
    g_strfreev (folders);

    g_ptr_array_sort (names, compare_names);
    for (i = 0, kept = 0; i < names->len; i++) {
        if (kept > 0 && strcmp (names->pdata[kept - 1], names->pdata[i]) == 0)
            g_free (names->pdata[i]);
        else
            names->pdata[kept++] = names->pdata[i];
    }
    g_ptr_array_set_size (names, kept);
    return names;
}

gchar *
mc_cmd_completion (MCData *mc, const char *cmd)
{
    GPtrArray *names = program_names ();
    const gchar *word, *first = NULL, *prefix;
    gsize word_length, length = 0, i;
    gint spaces;
    GString *result;

    if (*cmd == '\0')
        return NULL;

    word = cmd + mc_macro_prefix_len_wspace (mc, (char *) cmd);
    word_length = strlen (word);

    /* The completion is the longest beginning that all programs which start with the word share. */
    for (i = 0; i < names->len; i++) {
        const gchar *name = names->pdata[i];
        gsize same = 0;

        if (strncmp (name, word, word_length) != 0)
            continue;
        if (!first) {
            first = name;
            length = strlen (name);
            continue;
        }
        while (same < length && first[same] == name[same])
            same++;
        length = same;
    }
    if (!first || length == 0)
        return NULL;

    /* The macro prefix and the spaces after it stay as they were. */
    prefix = mc_macro_get_prefix (mc, (char *) cmd);
    result = g_string_new (prefix ? prefix : "");
    for (spaces = mc_macro_prefix_len_wspace (mc, (char *) cmd) - mc_macro_prefix_len (mc, (char *) cmd); spaces > 0;
         spaces--)
        g_string_append_c (result, ' ');
    g_string_append_len (result, first, (gssize) length);
    return g_string_free (result, FALSE);
}
