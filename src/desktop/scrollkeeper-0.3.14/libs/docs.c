/* copyright (C) 2000 Sun Microsystems, Inc. */

/*
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include <config.h>

#include <config.h>
#include <stdio.h>
#include <glib/gstdio.h>
#include <scrollkeeper.h>

#define DOC_FORMAT "%s\t%" G_GINT64_FORMAT "\t%s\t%" G_GINT64_FORMAT "\t%s\n"

static void
doc_free (gpointer data)
{
	SkDoc *doc = data;

	g_free (doc->omf_name);
	g_free (doc->url);
	g_free (doc->locale);
	g_free (doc);
}

static char *
docs_path (const char *database_dir)
{
	return g_build_filename (database_dir, "scrollkeeper_docs", NULL);
}

/* A missing file is an empty list. */
GPtrArray *
sk_docs_read (const char *database_dir)
{
	GPtrArray *docs = g_ptr_array_new_with_free_func (doc_free);
	char *path = docs_path (database_dir);
	char *contents;

	if (g_file_get_contents (path, &contents, NULL, NULL)) {
		char **lines = g_strsplit (contents, "\n", -1);

		for (gsize i = 0; lines[i] != NULL; i++) {
			char **fields = g_strsplit (lines[i], "\t", -1);

			if (g_strv_length (fields) == 5) {
				SkDoc *doc = g_new (SkDoc, 1);
				doc->omf_name = g_strdup (fields[0]);
				doc->id = g_ascii_strtoll (fields[1], NULL, 10);
				doc->url = g_strdup (fields[2]);
				doc->modified = g_ascii_strtoll (fields[3], NULL, 10);
				doc->locale = g_strdup (fields[4]);
				g_ptr_array_add (docs, doc);
			}
			g_strfreev (fields);
		}
		g_strfreev (lines);
		g_free (contents);
	}

	g_free (path);
	return docs;
}

gboolean
sk_docs_write (const char *database_dir, GPtrArray *docs)
{
	GString *contents = g_string_new (NULL);
	char *path = docs_path (database_dir);
	gboolean written;

	for (gsize i = 0; i < docs->len; i++) {
		const SkDoc *doc = g_ptr_array_index (docs, i);
		g_string_append_printf (contents, DOC_FORMAT, doc->omf_name, doc->id, doc->url, doc->modified, doc->locale);
	}

	written = g_file_set_contents (path, contents->str, (gssize) contents->len, NULL);
	g_string_free (contents, TRUE);
	g_free (path);
	return written;
}

SkDocId
sk_docs_add (const char *database_dir, const char *omf_name, const char *url, const char *locale)
{
	GPtrArray *docs = sk_docs_read (database_dir);
	char *path = docs_path (database_dir);
	GStatBuf buf;
	SkDocId id = 0;
	FILE *file;

	for (gsize i = 0; i < docs->len; i++) {
		const SkDoc *doc = g_ptr_array_index (docs, i);
		id = MAX (id, doc->id + 1);
	}
	g_ptr_array_unref (docs);

	file = g_stat (omf_name, &buf) == 0 ? g_fopen (path, "a") : NULL;
	g_free (path);
	if (file == NULL)
		return -1;

	fprintf (file, DOC_FORMAT, omf_name, id, url, (gint64) buf.st_mtime, locale);
	return fclose (file) == 0 ? id : -1;
}
