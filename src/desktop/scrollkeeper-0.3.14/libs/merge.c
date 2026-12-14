/* copyright (C) 2001 Sun Microsystems, Inc. */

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
#include <libxml/parser.h>
#include <scrollkeeper.h>

/* The returned text belongs to the node. */
static const xmlChar *
get_series_id (const xmlNode *doc)
{
	const xmlNode *node = sk_find_child (doc, "docseriesid");
	return node != NULL && node->children != NULL ? node->children->content : NULL;
}

static gboolean
has_series (const xmlNode *section, const xmlChar *series_id)
{
	for (const xmlNode *node = section->children; node != NULL; node = node->next) {
		const xmlChar *id = sk_is_element (node, "doc") ? get_series_id (node) : NULL;
		if (id != NULL && xmlStrcmp (id, series_id) == 0)
			return TRUE;
	}
	return FALSE;
}

static xmlNodePtr
find_section (const xmlNode *parent, const xmlChar *code)
{
	for (xmlNodePtr node = parent->children; node != NULL; node = node->next) {
		xmlChar *node_code;
		gboolean found;
		xmlNodePtr section;

		if (!sk_is_element (node, "sect"))
			continue;

		node_code = xmlGetProp (node, (const xmlChar *) "categorycode");
		found = node_code != NULL && xmlStrcmp (node_code, code) == 0;
		xmlFree (node_code);
		if (found)
			return node;

		section = find_section (node, code);
		if (section != NULL)
			return section;
	}
	return NULL;
}

/* Adds each document of the other list whose series the same section here lacks. */
static void
merge_sections (xmlNodePtr parent, const xmlNode *other_root)
{
	for (xmlNodePtr section = parent->children; section != NULL; section = section->next) {
		xmlChar *code;
		const xmlNode *other;

		if (!sk_is_element (section, "sect"))
			continue;

		code = xmlGetProp (section, (const xmlChar *) "categorycode");
		other = code != NULL ? find_section (other_root, code) : NULL;
		xmlFree (code);

		for (xmlNodePtr node = other != NULL ? other->children : NULL; node != NULL; node = node->next) {
			const xmlChar *id = sk_is_element (node, "doc") ? get_series_id (node) : NULL;
			if (id != NULL && !has_series (section, id))
				xmlAddChild (section, xmlDocCopyNode (node, section->doc, 1));
		}

		merge_sections (section, other_root);
	}
}

static xmlDocPtr
read_content_list (const char *database_dir, const char *locale, const char *basename)
{
	char *path = g_build_filename (database_dir, locale, basename, NULL);
	xmlDocPtr list = g_file_test (path, G_FILE_TEST_IS_REGULAR) ? xmlReadFile (path, NULL, 0) : NULL;

	g_free (path);
	return list;
}

/* The content list of the locale, completed with documents in the user's other languages. NULL when no list exists. */
xmlDocPtr
sk_merge_content_lists (const char *database_dir, const char *base_locale, const char *basename)
{
	const char *const *languages = g_get_language_names ();
	xmlDocPtr merged = read_content_list (database_dir, base_locale, basename);

	for (gsize i = 0; languages[i] != NULL; i++) {
		xmlDocPtr list;

		if (strcmp (languages[i], base_locale) == 0)
			continue;

		list = read_content_list (database_dir, languages[i], basename);
		if (merged == NULL)
			merged = list;
		else if (list != NULL) {
			merge_sections (xmlDocGetRootElement (merged), xmlDocGetRootElement (list));
			xmlFreeDoc (list);
		}
	}

	return merged;
}
