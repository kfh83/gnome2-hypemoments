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
#include <string.h>
#include <glib/gi18n.h>
#include <glib/gstdio.h>
#include <libxml/parser.h>
#include <scrollkeeper.h>

static void
remove_docs (xmlNodePtr parent, GHashTable *ids)
{
	xmlNodePtr next;

	for (xmlNodePtr node = parent->children; node != NULL; node = next) {
		next = node->next;

		if (sk_is_element (node, "doc")) {
			xmlChar *text = xmlGetProp (node, (const xmlChar *) "docid");
			SkDocId id = text != NULL ? g_ascii_strtoll ((const char *) text, NULL, 10) : -1;

			xmlFree (text);
			if (g_hash_table_contains (ids, &id)) {
				xmlUnlinkNode (node);
				xmlFreeNode (node);
			}
		}
		else if (node->type == XML_ELEMENT_NODE)
			remove_docs (node, ids);
	}
}

static void
remove_from_content_list (const char *database_dir, const char *locale, const char *name, GHashTable *ids, SkOutput output)
{
	char *path = g_build_filename (database_dir, locale, name, NULL);
	xmlDocPtr list = xmlReadFile (path, NULL, 0);

	if (list == NULL)
		sk_message (output, SK_OUTPUT_VERBOSE, "(remove_docs_from_content_list)", _("wrong content list file %s\n"), path);
	else {
		remove_docs ((xmlNodePtr) list, ids);
		xmlSaveFile (path, list);
		xmlFreeDoc (list);
	}
	g_free (path);
}

static void
remove_extracted (const char *database_dir, const char *type, SkDocId id)
{
	char *name = g_strdup_printf ("%" G_GINT64_FORMAT, id);
	char *path = g_build_filename (database_dir, type, name, NULL);

	g_unlink (path);
	g_free (path);
	g_free (name);
}

void
sk_uninstall (const char *omf_name, const char *database_dir, SkOutput output)
{
	GPtrArray *docs = sk_docs_read (database_dir);
	GHashTable *ids = g_hash_table_new_full (g_int64_hash, g_int64_equal, g_free, NULL);
	GHashTable *locales = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	GHashTableIter iter;
	gpointer locale;

	for (gsize i = docs->len; i-- > 0; ) {
		const SkDoc *doc = g_ptr_array_index (docs, i);

		if (strcmp (doc->omf_name, omf_name) != 0)
			continue;

		remove_extracted (database_dir, "TOC", doc->id);
		remove_extracted (database_dir, "index", doc->id);
		g_hash_table_add (ids, g_memdup2 (&doc->id, sizeof doc->id));
		g_hash_table_add (locales, g_strdup (doc->locale));
		g_ptr_array_remove_index (docs, (guint) i);
	}

	g_hash_table_iter_init (&iter, locales);
	while (g_hash_table_iter_next (&iter, &locale, NULL)) {
		remove_from_content_list (database_dir, locale, "scrollkeeper_cl.xml", ids, output);
		remove_from_content_list (database_dir, locale, "scrollkeeper_extended_cl.xml", ids, output);
	}

	if (g_hash_table_size (ids) > 0 && !sk_docs_write (database_dir, docs))
		sk_message (output, SK_OUTPUT_DEFAULT, "(uninstall)", _("[!] Cannot write to the database: %s\n"), database_dir);

	g_hash_table_unref (locales);
	g_hash_table_unref (ids);
	g_ptr_array_unref (docs);
}
