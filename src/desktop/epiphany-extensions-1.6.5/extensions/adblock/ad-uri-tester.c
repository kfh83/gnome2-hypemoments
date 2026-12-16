/*
 *  Copyright (C) 2004 Adam Hooper
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 *  $Id: ad-uri-tester.c,v 1.5 2005/02/01 14:17:46 chpe Exp $
 */

#include "config.h"

#include "ad-uri-tester.h"

#include <glib.h>

#include "ephy-file-helpers.h"
#include "ephy-debug.h"

#define AD_URI_TESTER_DEFAULT_BLACKLIST_FILENAME	"adblock-patterns"
#define	AD_URI_TESTER_BLACKLIST_FILENAME		"blacklist"
#define AD_URI_TESTER_WHITELIST_FILENAME		"whitelist"

static gint AdUriTesterPrivate_offset;
#define AD_URI_TESTER_GET_PRIVATE(object) ((AdUriTesterPrivate *) G_STRUCT_MEMBER_P ((object), AdUriTesterPrivate_offset))

static void ad_uri_tester_class_init (gpointer g_class, gpointer class_data);
static void ad_uri_tester_init (GTypeInstance *instance, gpointer g_class);

static GObjectClass *parent_class = NULL;

static GType type = 0;

struct _AdUriTesterPrivate
{
	GHashTable *blacklist;
	GHashTable *whitelist;
};

typedef struct
{
	const char *uri;
	unsigned int len;
} UriWithLen;

GType
ad_uri_tester_get_type (void)
{
	return type;
}

GType
ad_uri_tester_register_type (GTypeModule *module)
{
	static const GTypeInfo our_info =
	{
		sizeof (AdUriTesterClass),
		NULL, /* base_init */
		NULL, /* base_finalize */
		ad_uri_tester_class_init,
		NULL, /* class_finalize */
		NULL, /* class_data */
		sizeof (AdUriTester),
		0, /* n_preallocs */
		ad_uri_tester_init,
		NULL /* value_table */
	};

	type = g_type_module_register_type (module,
					    G_TYPE_OBJECT,
					    "AdUriTester",
					    &our_info, 0);
	AdUriTesterPrivate_offset = sizeof (AdUriTesterPrivate);

	return type;
}

AdUriTester *
ad_uri_tester_new (void)
{
	return g_object_new (TYPE_AD_URI_TESTER, NULL);
}

static gboolean
match_uri (gpointer key,
	   gpointer value,
	   gpointer user_data)
{
	const GRegex *regex = (const GRegex *) value;
	const UriWithLen *uri_with_len = (const UriWithLen *) user_data;

	if (g_regex_match (regex, uri_with_len->uri, 0, NULL))
	{
		LOG ("Blocking '%s' with pattern '%s'",
		     uri_with_len->uri, (const char *) key);

		return TRUE;
	}

	return FALSE;
}

/**
 * ad_uri_tester_test_uri:
 * @tester: an AdUriTester
 * @uri: an URL to test
 * @type: type of resource this URL is
 *
 * @return %TRUE if this URL should be blocked
 */
gboolean
ad_uri_tester_test_uri (AdUriTester *tester,
			const char *uri,
			AdUriCheckType type)
{
	const char *pattern;
	UriWithLen uri_with_len;

	if (type == AD_URI_CHECK_TYPE_DOCUMENT)
	{
		return FALSE;
	}

	uri_with_len.uri = uri;
	uri_with_len.len = g_utf8_strlen (uri, -1);

	pattern = g_hash_table_find (tester->priv->blacklist,
				     (GHRFunc) match_uri, &uri_with_len);

	if (pattern == NULL)
	{
		return FALSE;
	}

	pattern = g_hash_table_find (tester->priv->whitelist,
				     (GHRFunc) match_uri, &uri_with_len);

	return pattern == NULL;
}

static void
load_patterns_file (GHashTable *patterns,
		    const char *filename)
{
	char *contents;
	char **lines;
	char **t;
	char *line;
	GRegex *regex;
	GError *err = NULL;

	if (!g_file_get_contents (filename, &contents, NULL, NULL))
	{
		g_warning ("Could not read from file '%s'", filename);
		return;
	}

	t = lines = g_strsplit (contents, "\n", 0);

	while (TRUE)
	{
		line = *t++;
		if (line == NULL) break;

		if (*line == '#') continue; /* comment */

		g_strstrip (line);

		if (*line == '\0') continue; /* empty line */

		regex = g_regex_new (line, G_REGEX_OPTIMIZE, 0, &err);

		if (regex == NULL)
		{
			g_warning ("Could not compile expression \"%s\": %s",
				   line, err ? err->message : "unknown");
			g_clear_error (&err);
			continue;
		}

		g_hash_table_insert (patterns, g_strdup (line), regex);
	}

	g_strfreev (lines);
	g_free (contents);
}

static void
load_patterns (AdUriTester *tester)
{
	char *filename;

	filename = g_build_filename (ephy_dot_dir (), "extensions", "data",
				     "adblock", AD_URI_TESTER_BLACKLIST_FILENAME,
				     NULL);
	if (g_file_test (filename, G_FILE_TEST_IS_REGULAR))
	{
		load_patterns_file (tester->priv->blacklist, filename);
	}
	g_free (filename);

	filename = g_build_filename (SHARE_DIR,
				     AD_URI_TESTER_DEFAULT_BLACKLIST_FILENAME,
				     NULL);
	if (g_file_test (filename, G_FILE_TEST_IS_REGULAR))
	{
		load_patterns_file (tester->priv->blacklist, filename);
	}
	g_free (filename);

	filename = g_build_filename (ephy_dot_dir (), "extensions", "data",
				     "adblock", AD_URI_TESTER_WHITELIST_FILENAME,
				     NULL);
	if (g_file_test (filename, G_FILE_TEST_IS_REGULAR))
	{
		load_patterns_file (tester->priv->whitelist, filename);
	}
	g_free (filename);
}

static void
ad_uri_tester_init (GTypeInstance *instance, gpointer g_class)
{
	AdUriTester *tester = (AdUriTester *) instance;

	LOG ("AdUriTester initializing %p", tester);

	tester->priv = AD_URI_TESTER_GET_PRIVATE (tester);

	tester->priv->blacklist = g_hash_table_new_full (g_str_hash,
							 g_str_equal,
							 g_free,
							 (GDestroyNotify) g_regex_unref);

	tester->priv->whitelist = g_hash_table_new_full (g_str_hash,
							 g_str_equal,
							 g_free,
							 (GDestroyNotify) g_regex_unref);
	load_patterns (tester);
}

static void
ad_uri_tester_finalize (GObject *object)
{
	AdUriTesterPrivate *priv = AD_URI_TESTER_GET_PRIVATE (AD_URI_TESTER (object));

	LOG ("AdUriTester finalizing %p", object);

	g_hash_table_destroy (priv->blacklist);
	g_hash_table_destroy (priv->whitelist);

	G_OBJECT_CLASS (parent_class)->finalize (object);
}

static void
ad_uri_tester_class_init (gpointer g_class, gpointer class_data)
{
	AdUriTesterClass *klass = (AdUriTesterClass *) g_class;
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	parent_class = g_type_class_peek_parent (klass);

	if (AdUriTesterPrivate_offset != 0)
		g_type_class_adjust_private_offset (g_class, &AdUriTesterPrivate_offset);

	object_class->finalize = ad_uri_tester_finalize;
}
