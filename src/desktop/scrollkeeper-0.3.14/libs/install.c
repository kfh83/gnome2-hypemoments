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
#include <libxml/parser.h>
#include <libxml/valid.h>
#include <scrollkeeper.h>

/* What the content lists say about a document */
typedef struct {
	const char *omf_name;
	SkDocId id;
	char *url;
	char *title;
	char *format;
	char *series_id;
} DocEntry;

static const char *const list_names[] = { "scrollkeeper_cl.xml", "scrollkeeper_extended_cl.xml" };

#define EXTENDED_LIST 1

static char *
get_child_property (xmlNodePtr parent, const char *name, const char *property)
{
	xmlNodePtr node = sk_find_child (parent, name);
	return node != NULL ? (char *) xmlGetProp (node, (const xmlChar *) property) : NULL;
}

/* The database's directory for the locale, or for the locale without its encoding and its country. A language that has neither gets
 * a directory of its own. NULL when the locale is not a usable name. */
static char *
get_locale (const char *database_dir, const char *locale, SkOutput output)
{
	static const char separators[] = { '.', '_' };
	char *best = g_strdup (locale);

	for (gsize i = 0; ; i++) {
		char *path = g_build_filename (database_dir, best, "scrollkeeper_cl.xml", NULL);
		gboolean found = g_file_test (path, G_FILE_TEST_IS_REGULAR);
		char *end;

		g_free (path);
		if (found)
			return best;
		if (i == G_N_ELEMENTS (separators))
			break;

		end = strrchr (best, separators[i]);
		if (end != NULL)
			*end = '\0';
	}

	g_free (best);
	best = g_strndup (locale, strcspn (locale, "."));
	if (best[0] != '\0' && strchr (best, '/') == NULL && sk_database_add_language (database_dir, best, output))
		return best;

	g_free (best);
	return NULL;
}

static void G_GNUC_PRINTF (2, 3)
validation_message (void *data, const char *format, ...)
{
	const SkOutput *output = data;
	va_list args;
	char *message;

	va_start (args, format);
	message = g_strdup_vprintf (format, args);
	va_end (args);

	sk_message (*output, SK_OUTPUT_VERBOSE, "(install)", _("OMF validation error: %s"), message);
	g_free (message);
}

static gboolean
validate (xmlDocPtr omf_doc, const char *omf_name, SkOutput output)
{
	char *path = g_build_filename (sk_dtd_dir, "scrollkeeper-omf.dtd", NULL);
	xmlDtdPtr dtd = xmlParseDTD (NULL, (const xmlChar *) path);
	gboolean valid = FALSE;

	if (dtd == NULL)
		sk_message (output, SK_OUTPUT_DEFAULT, "(install)", _("Could not parse ScrollKeeper-OMF DTD: %s\n"), path);
	else {
		xmlValidCtxtPtr context = xmlNewValidCtxt ();

		context->userData = &output;
		context->error = validation_message;
		context->warning = validation_message;
		valid = xmlValidateDtd (context, omf_doc, dtd) == 1;
		if (!valid)
			sk_message (output, SK_OUTPUT_DEFAULT, "(install)", _("OMF file [%s] does not validate against ScrollKeeper-OMF DTD: %s\n"), omf_name, path);
		xmlFreeValidCtxt (context);
		xmlFreeDtd (dtd);
	}

	g_free (path);
	return valid;
}

/* Follows a category such as GNOME|Applications through the tree. Each section's code joins the names on its path. */
static xmlNodePtr
find_section (xmlNodePtr root, const char *category)
{
	char **names = g_strsplit (category, "|", -1);
	GString *code = g_string_new (NULL);
	xmlNodePtr section = root;

	for (gsize i = 0; names[i] != NULL && section != NULL; i++) {
		xmlNodePtr node;

		if (names[i][0] == '\0')
			continue;

		g_string_append (code, names[i]);
		for (node = section->children; node != NULL; node = node->next) {
			xmlChar *node_code = sk_is_element (node, "sect") ? xmlGetProp (node, (const xmlChar *) "categorycode") : NULL;
			gboolean found = node_code != NULL && xmlStrcmp (node_code, (const xmlChar *) code->str) == 0;

			xmlFree (node_code);
			if (found)
				break;
		}
		section = node;
	}

	g_string_free (code, TRUE);
	g_strfreev (names);
	return section != root ? section : NULL;
}

static void
add_to_section (xmlNodePtr section, const DocEntry *entry, const xmlNode *toc)
{
	xmlNodePtr node = xmlNewChild (section, NULL, (const xmlChar *) "doc", NULL);
	char *id = g_strdup_printf ("%" G_GINT64_FORMAT, entry->id);

	xmlNewProp (node, (const xmlChar *) "docid", (const xmlChar *) id);
	xmlNewTextChild (node, NULL, (const xmlChar *) "doctitle", (const xmlChar *) entry->title);
	xmlNewTextChild (node, NULL, (const xmlChar *) "docomf", (const xmlChar *) entry->omf_name);
	xmlNewTextChild (node, NULL, (const xmlChar *) "docsource", (const xmlChar *) entry->url);
	xmlNewTextChild (node, NULL, (const xmlChar *) "docformat", (const xmlChar *) entry->format);
	xmlNewTextChild (node, NULL, (const xmlChar *) "docseriesid", (const xmlChar *) entry->series_id);
	if (toc != NULL)
		xmlAddChild (node, xmlDocCopyNode ((xmlNodePtr) toc, node->doc, 1));
	g_free (id);
}

/* Only the extended list has tables of contents. */
static gboolean
add_to_content_list (const char *path, const xmlNode *resource, const DocEntry *entry, xmlDocPtr toc, gboolean extended, SkOutput output)
{
	xmlDocPtr list = xmlReadFile (path, NULL, 0);
	xmlNodePtr root = list != NULL ? xmlDocGetRootElement (list) : NULL;
	gboolean saved = FALSE;

	if (root == NULL)
		sk_message (output, SK_OUTPUT_DEFAULT, "(install)", _("Content list file does not exist, is not readable, or is not well-formed XML: %s\n"), path);
	else {
		for (xmlNodePtr node = resource->children; node != NULL; node = node->next) {
			xmlChar *category = sk_is_element (node, "subject") ? xmlGetProp (node, (const xmlChar *) "category") : NULL;
			xmlNodePtr section;

			if (category == NULL)
				continue;

			section = find_section (root, (const char *) category);
			if (section != NULL)
				add_to_section (section, entry, extended && toc != NULL ? xmlDocGetRootElement (toc) : NULL);
			else if (!extended)
				sk_message (output, SK_OUTPUT_VERBOSE, "(install)", _("[!] %s: unknown category: %s\n"), entry->omf_name, (const char *) category);
			xmlFree (category);
		}

		saved = xmlSaveFile (path, list) >= 0;
		if (!saved)
			sk_message (output, SK_OUTPUT_DEFAULT, "(install)", _("[!] Cannot write content list file: %s\n"), path);
	}

	xmlFreeDoc (list);
	return saved;
}

/* Writes the document's table of contents and index into the database. Returns the table of contents. */
static xmlDocPtr
extract (const DocEntry *entry, const char *database_dir, SkOutput output)
{
	char *id = g_strdup_printf ("%" G_GINT64_FORMAT, entry->id);
	char *toc_stylesheet = g_build_filename (sk_stylesheet_dir, "toc.xsl", NULL);
	char *index_stylesheet = g_build_filename (sk_stylesheet_dir, "index.xsl", NULL);
	char *toc_path = g_build_filename (database_dir, "TOC", id, NULL);
	char *index_path = g_build_filename (database_dir, "index", id, NULL);
	const SkTransform transforms[] = {
		{ toc_stylesheet, toc_path },
		{ index_stylesheet, index_path },
	};
	const char *document = g_str_has_prefix (entry->url, "file:") ? entry->url + strlen ("file:") : entry->url;
	xmlDocPtr toc = NULL;

	sk_apply_stylesheets (document, "xml", transforms, G_N_ELEMENTS (transforms), output);
	if (g_file_test (toc_path, G_FILE_TEST_IS_REGULAR))
		toc = xmlReadFile (toc_path, NULL, XML_PARSE_NOERROR | XML_PARSE_NOWARNING);

	g_free (index_path);
	g_free (toc_path);
	g_free (index_stylesheet);
	g_free (toc_stylesheet);
	g_free (id);
	return toc;
}

static gboolean
install_resource (xmlNodePtr resource, const char *omf_name, const char *database_dir, SkOutput output)
{
	DocEntry entry = { .omf_name = omf_name };
	xmlNodePtr title = sk_find_child (resource, "title");
	char *language = get_child_property (resource, "language", "code");
	char *locale = language != NULL ? get_locale (database_dir, language, output) : NULL;
	xmlDocPtr toc = NULL;
	gboolean installed = FALSE;

	entry.url = get_child_property (resource, "identifier", "url");
	entry.format = get_child_property (resource, "format", "mime");
	entry.series_id = get_child_property (resource, "relation", "seriesid");
	entry.title = title != NULL ? (char *) xmlNodeGetContent (title) : NULL;

	if (locale == NULL) {
		sk_message (output, SK_OUTPUT_VERBOSE, "(install)", _("[!] %s: cannot be listed under the language: %s\n"), omf_name, language != NULL ? language : "");
		installed = TRUE;
		goto done;
	}
	if (entry.url == NULL || entry.format == NULL || entry.title == NULL)
		goto done;
	g_strstrip (entry.title);

	entry.id = sk_docs_add (database_dir, omf_name, entry.url, locale);
	if (entry.id < 0) {
		sk_message (output, SK_OUTPUT_DEFAULT, "(install)", _("[!] Cannot write to the database: %s\n"), database_dir);
		goto done;
	}

	if (strcmp (entry.format, "text/xml") == 0)
		toc = extract (&entry, database_dir, output);

	installed = TRUE;
	if (entry.series_id == NULL) {
		sk_message (output, SK_OUTPUT_VERBOSE, "(install)", _("[!] %s: not listed, because it has no series id\n"), omf_name);
		goto done;
	}

	for (gsize i = 0; i < G_N_ELEMENTS (list_names); i++) {
		char *path = g_build_filename (database_dir, locale, list_names[i], NULL);

		if (!add_to_content_list (path, resource, &entry, toc, i == EXTENDED_LIST, output))
			installed = FALSE;
		g_free (path);
	}

done:
	xmlFreeDoc (toc);
	xmlFree (entry.title);
	xmlFree (entry.series_id);
	xmlFree (entry.format);
	xmlFree (entry.url);
	g_free (locale);
	xmlFree (language);
	return installed;
}

gboolean
sk_install (const char *omf_name, const char *database_dir, SkOutput output)
{
	xmlDocPtr omf_doc = xmlReadFile (omf_name, NULL, XML_PARSE_NOENT);
	gboolean installed = TRUE;

	if (omf_doc == NULL) {
		sk_message (output, SK_OUTPUT_DEFAULT, "(install)", _("OMF file does not exist, is not readable, or is not well-formed XML: %s\n"), omf_name);
		return FALSE;
	}
	if (!validate (omf_doc, omf_name, output)) {
		xmlFreeDoc (omf_doc);
		return FALSE;
	}

	for (xmlNodePtr node = xmlDocGetRootElement (omf_doc)->children; node != NULL; node = node->next) {
		if (sk_is_element (node, "resource") && !install_resource (node, omf_name, database_dir, output))
			installed = FALSE;
	}

	xmlFreeDoc (omf_doc);
	return installed;
}
