#include <config.h>

#include "version-info.h"

#include <stdio.h>
#include <libxml/parser.h>
#include <libxml/tree.h>

/* The position among the user's languages. A lower one is better, and unwanted languages are last. */
static guint
language_rank (const char *language)
{
	const char * const *names = g_get_language_names ();
	guint i;

	for (i = 0; names[i] != NULL; i++)
		if (g_str_equal (names[i], language))
			break;
	return i;
}

/* The text of an element on one line, or NULL when there is none */
static char *
get_text (xmlNodePtr node)
{
	xmlChar *content = xmlNodeGetContent (node);
	char *text = g_strstrip (g_strdelimit (g_strdup ((const char *) content), "\n", ' '));

	xmlFree (content);
	if (text[0] == '\0')
		g_clear_pointer (&text, g_free);
	return text;
}

/* A paragraph without a language starts a group, and its translations follow it. */
static char **
load_description (xmlNodePtr parent)
{
	GPtrArray *paragraphs = g_ptr_array_new ();
	guint best_rank = G_MAXUINT;
	xmlNodePtr node;

	for (node = parent->children; node != NULL; node = node->next) {
		g_autofree char *text = NULL;
		xmlChar *language;
		guint rank;

		if (node->type != XML_ELEMENT_NODE || !xmlStrEqual (node->name, BAD_CAST "p"))
			continue;
		text = get_text (node);
		if (text == NULL)
			continue;

		language = xmlNodeGetLang (node);
		rank = language_rank (language != NULL ? (const char *) language : "C");
		if (language == NULL || paragraphs->len == 0) {
			g_ptr_array_add (paragraphs, g_steal_pointer (&text));
			best_rank = rank;
		} else if (rank < best_rank) {
			g_free (paragraphs->pdata[paragraphs->len - 1]);
			paragraphs->pdata[paragraphs->len - 1] = g_steal_pointer (&text);
			best_rank = rank;
		}
		xmlFree (language);
	}

	g_ptr_array_add (paragraphs, NULL);
	return (char **) g_ptr_array_free (paragraphs, FALSE);
}

static char *
format_date (const char *value)
{
	GDateTime *date;
	char *text;
	int year, month, day;

	if (value == NULL || sscanf (value, "%d-%d-%d", &year, &month, &day) < 3)
		return NULL;
	date = g_date_time_new_utc (year, month, day, 0, 0, 0);
	if (date == NULL)
		return NULL;
	text = g_date_time_format (date, "%x");
	g_date_time_unref (date);
	return text;
}

VersionInfo *
version_info_load (const char *file)
{
	g_autofree char *platform = NULL;
	g_autofree char *minor = NULL;
	g_autofree char *micro = NULL;
	g_autofree char *date = NULL;
	VersionInfo *info;
	xmlNodePtr root, node;
	xmlDocPtr document;

	document = xmlParseFile (file);
	if (document == NULL)
		return NULL;
	root = xmlDocGetRootElement (document);
	if (root == NULL || !xmlStrEqual (root->name, BAD_CAST "gnome-version")) {
		xmlFreeDoc (document);
		return NULL;
	}

	info = g_new0 (VersionInfo, 1);
	const struct {
		const char  *name;
		char       **value;
	} fields[] = {
		{"platform", &platform},
		{"minor", &minor},
		{"micro", &micro},
		{"distributor", &info->distributor},
		{"date", &date},
	};
	for (node = root->children; node != NULL; node = node->next) {
		gsize i;

		for (i = 0; i < G_N_ELEMENTS (fields); i++) {
			if (g_str_equal (node->name, fields[i].name)) {
				g_free (*fields[i].value);
				*fields[i].value = get_text (node);
			}
		}
		if (info->description == NULL && xmlStrEqual (node->name, BAD_CAST "description"))
			info->description = load_description (node);
	}
	xmlFreeDoc (document);

	/* The first missing number ends the version. */
	if (platform != NULL)
		info->version = g_strjoin (".", platform, minor, minor != NULL ? micro : NULL, NULL);
	info->date = format_date (date);
	return info;
}

void
version_info_free (VersionInfo *info)
{
	g_free (info->version);
	g_free (info->distributor);
	g_free (info->date);
	g_strfreev (info->description);
	g_free (info);
}
