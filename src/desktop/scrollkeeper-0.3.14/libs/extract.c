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
#include <glib/gi18n.h>
#include <libxml/parser.h>
#include <libxml/xinclude.h>
#include <libxslt/transform.h>
#include <libxslt/xsltInternals.h>
#include <libxslt/xsltutils.h>
#include <scrollkeeper.h>

#define PARSE_OPTIONS (XML_PARSE_NOENT | XML_PARSE_DTDLOAD)
#define DOCBOOK_PUBLIC_ID "-//OASIS//DTD DocBook XML V4.2//EN"
#define DOCBOOK_SYSTEM_ID "http://www.oasis-open.org/docbook/xml/4.2/docbookx.dtd"

/* The name of the document's root element, from its document type declaration */
static char *
get_doctype (const char *input_file)
{
	char *contents, *start, *doctype = NULL;

	if (!g_file_get_contents (input_file, &contents, NULL, NULL))
		return NULL;

	start = strstr (contents, "DOCTYPE");
	if (start != NULL) {
		start += strlen ("DOCTYPE");
		start += strspn (start, " \t\r\n");
		doctype = g_strndup (start, strcspn (start, " \t\r\n>["));
	}

	g_free (contents);
	return doctype;
}

static xmlDocPtr
read_sgml (const char *input_file, SkOutput output)
{
	char *program, *doctype, *xml = NULL, *line_end;
	GError *error = NULL;
	xmlDocPtr doc = NULL;

	doctype = get_doctype (input_file);
	if (doctype == NULL)
		return NULL;

	/* OpenSP and SP name the converter differently. */
	program = g_find_program_in_path ("osx");
	if (program == NULL)
		program = g_find_program_in_path ("sgml2xml");
	if (program == NULL) {
		sk_message (output, SK_OUTPUT_DEFAULT, "(apply_stylesheets)", _("[!] Cannot read %s: the OpenSP program osx is not installed.\n"), input_file);
		g_free (doctype);
		return NULL;
	}

	{
		char *path = g_canonicalize_filename (input_file, NULL);
		char *argv[] = { program, "-xlower", path, NULL };

		if (!g_spawn_sync (NULL, argv, NULL, G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, &xml, NULL, NULL, &error)) {
			sk_message (output, SK_OUTPUT_DEFAULT, "(apply_stylesheets)", "%s\n", error->message);
			g_error_free (error);
		}
		g_free (path);
	}

	/* The converter leaves out the document type, which belongs after the XML declaration in the first line. */
	line_end = xml != NULL ? strchr (xml, '\n') : NULL;
	if (line_end != NULL) {
		char *text;

		*line_end = '\0';
		text = g_strdup_printf ("%s\n<!DOCTYPE %s PUBLIC \"%s\" \"%s\">\n%s", xml, doctype, DOCBOOK_PUBLIC_ID, DOCBOOK_SYSTEM_ID, line_end + 1);
		doc = xmlReadDoc ((const xmlChar *) text, input_file, NULL, PARSE_OPTIONS);
		g_free (text);
	}

	g_free (xml);
	g_free (program);
	g_free (doctype);
	return doc;
}

static gboolean
apply_stylesheet (xmlDocPtr doc, const SkTransform *transform, SkOutput output)
{
	xsltStylesheetPtr stylesheet;
	xmlDocPtr result;
	gboolean saved = FALSE;

	stylesheet = xsltParseStylesheetFile ((const xmlChar *) transform->stylesheet);
	if (stylesheet == NULL) {
		sk_message (output, SK_OUTPUT_DEFAULT, "(apply_stylesheets)", _("[!] Cannot read stylesheet file: %s\n"), transform->stylesheet);
		return FALSE;
	}

	result = xsltApplyStylesheet (stylesheet, doc, NULL);
	if (result != NULL)
		saved = xsltSaveResultToFilename (transform->output, result, stylesheet, 0) >= 0;
	if (!saved)
		sk_message (output, SK_OUTPUT_DEFAULT, "(apply_stylesheets)", _("[!] Cannot write output file: %s\n"), transform->output);

	xmlFreeDoc (result);
	xsltFreeStylesheet (stylesheet);
	return saved;
}

gboolean
sk_apply_stylesheets (const char *input_file, const char *type, const SkTransform *transforms, gsize count, SkOutput output)
{
	xmlDocPtr doc;
	gboolean applied = TRUE;

	if (strcmp (type, "sgml") == 0)
		doc = read_sgml (input_file, output);
	else if (strcmp (type, "xml") == 0)
		doc = xmlReadFile (input_file, NULL, PARSE_OPTIONS);
	else {
		sk_message (output, SK_OUTPUT_DEFAULT, "(apply_stylesheets)", _("Cannot apply stylesheet to document of type: %s\n"), type);
		return FALSE;
	}

	if (doc == NULL) {
		sk_message (output, SK_OUTPUT_DEFAULT, "(apply_stylesheets)", _("Document is not well-formed XML: %s\n"), input_file);
		return FALSE;
	}
	xmlXIncludeProcess (doc);

	for (gsize i = 0; i < count; i++) {
		if (!apply_stylesheet (doc, &transforms[i], output))
			applied = FALSE;
	}

	xmlFreeDoc (doc);
	return applied;
}
