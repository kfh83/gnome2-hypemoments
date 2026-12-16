/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 4 -*- */
/*
 * Copyright (C) 2003 Shaun McCance  <shaunm@gnome.org>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 *
 * Author: Shaun McCance  <shaunm@gnome.org>
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <string.h>
#include <glib.h>
#include <glib/gi18n.h>
#include <libgnomevfs/gnome-vfs.h>
#include <libxml/parser.h>
#include <libxml/parserInternals.h>
#include <libxml/xmlreader.h>
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>
#include <libxml/HTMLtree.h>
#include <libxslt/xslt.h>
#include <libxslt/templates.h>
#include <libxslt/transform.h>
#include <libxslt/extensions.h>
#include <libxslt/xsltInternals.h>
#include <libxslt/xsltutils.h>

#include "yelp-error.h"
#include "yelp-settings.h"
#include "yelp-toc-pager.h"
#include "yelp-utils.h"

#ifdef YELP_DEBUG
#define d(x) x
#else
#define d(x)
#endif

#define YELP_NAMESPACE "http://www.gnome.org/yelp/ns"

#define TOC_STYLESHEET  "xslt/toc2html.xsl"

typedef gboolean      (*ProcessFunction)        (YelpTocPager      *pager);

typedef struct _YelpListing YelpListing;

struct _YelpTocPagerPriv {
    gboolean      sk_docomf;
    GSList       *omf_pending;

#ifdef ENABLE_MAN
    gint    mandirs_i;
    gint    langs_i;
    gint    manpaths_i;
    gchar **manpaths;

    GHashTable *man_secthash;
    GHashTable *man_manhash;
#endif

#ifdef ENABLE_INFO
    GSList       *info_dir_pending;
    GSList       *info_pending;
#endif

    xmlDocPtr     toc_doc;

    GHashTable   *unique_hash;
    GHashTable   *category_hash;

    xmlParserCtxtPtr  parser;

    ProcessFunction   pending_func;
    gint              process_i;
    guint             idle_id;

    gboolean      cancel;
    gint          pause_count;

    xsltStylesheetPtr       stylesheet;
    xsltTransformContextPtr transformContext;
};

static void          toc_pager_class_init      (gpointer           klass,
						gpointer           class_data);
static void          toc_pager_init            (GTypeInstance     *instance,
						gpointer           g_class);
static void          toc_pager_dispose         (GObject           *gobject);

static void          toc_pager_error           (YelpPager        *pager);
static void          toc_pager_cancel          (YelpPager        *pager);
static void          toc_pager_finish          (YelpPager        *pager);

static gboolean      toc_pager_process         (YelpPager         *pager);
static const gchar * toc_pager_resolve_frag    (YelpPager         *pager,
						const gchar       *frag_id);
static GtkTreeModel *toc_pager_get_sections    (YelpPager         *pager);

static gboolean      toc_process_pending       (YelpTocPager      *pager);


static gboolean      process_read_menu         (YelpTocPager      *pager);
static gboolean      process_xslt              (YelpTocPager      *pager);
static gboolean      process_read_scrollkeeper (YelpTocPager      *pager);
static gboolean      process_omf_pending       (YelpTocPager      *pager);
#ifdef ENABLE_MAN
static gboolean      process_mandir_pending    (YelpTocPager      *pager);
#endif
#ifdef ENABLE_INFO
static gboolean      process_info_dir_pending  (YelpTocPager      *pager);
static gboolean      process_info_pending      (YelpTocPager      *pager);
#endif

static void          toc_add_doc_info          (YelpTocPager      *pager,
						YelpDocInfo       *doc_info);
static void          toc_remove_doc_info       (YelpTocPager      *pager,
						YelpDocInfo       *doc_info);
static void          xml_trim_titles           (xmlNodePtr         node);
static void          xslt_yelp_document        (xsltTransformContextPtr ctxt,
						xmlNodePtr              node,
						xmlNodePtr              inst,
						xsltStylePreCompPtr     comp);

static YelpPagerClass *parent_class;

static YelpTocPager   *toc_pager;

GType
yelp_toc_pager_get_type (void)
{
    static gsize type = 0;

    if (g_once_init_enter (&type)) {
	static const GTypeInfo info = {
	    sizeof (YelpTocPagerClass),
	    NULL,
	    NULL,
	    toc_pager_class_init,
	    NULL,
	    NULL,
	    sizeof (YelpTocPager),
	    0,
	    toc_pager_init,
	    NULL
	};
	GType t = g_type_register_static (YELP_TYPE_PAGER,
					  "YelpTocPager",
					  &info, 0);
	g_once_init_leave (&type, t);
    }
    return type;
}

static void
toc_pager_class_init (gpointer klass, gpointer class_data)
{
    GObjectClass   *object_class = G_OBJECT_CLASS (klass);
    YelpPagerClass *pager_class  = YELP_PAGER_CLASS (klass);

    parent_class = g_type_class_peek_parent (klass);

    object_class->dispose = toc_pager_dispose;

    pager_class->error        = toc_pager_error;
    pager_class->cancel       = toc_pager_cancel;
    pager_class->finish       = toc_pager_finish;

    pager_class->process      = toc_pager_process;
    pager_class->resolve_frag = toc_pager_resolve_frag;
    pager_class->get_sections = toc_pager_get_sections;
}

static void
toc_pager_init (GTypeInstance *instance, gpointer g_class)
{
    YelpTocPager *pager = YELP_TOC_PAGER (instance);
    YelpTocPagerPriv *priv;

    priv = g_new0 (YelpTocPagerPriv, 1);
    pager->priv = priv;

    priv->parser = xmlNewParserCtxt ();

    priv->unique_hash   = g_hash_table_new (g_str_hash, g_str_equal);
    priv->category_hash = g_hash_table_new_full (g_str_hash, g_str_equal,
						 g_free,     NULL);

    priv->cancel       = FALSE;
    priv->pause_count  = 0;
    priv->pending_func = NULL;
    priv->process_i    = 0;
}

static void
toc_pager_dispose (GObject *object)
{
    YelpTocPager *pager = YELP_TOC_PAGER (object);
    YelpTocPagerPriv *priv = pager->priv;

    if (priv) {
	if (priv->idle_id) {
	    g_source_remove (priv->idle_id);
	    priv->idle_id = 0;
	}
	if (priv->omf_pending) {
	    g_slist_free_full (priv->omf_pending, g_free);
	    priv->omf_pending = NULL;
	}
#ifdef ENABLE_MAN
	if (priv->manpaths) {
	    g_strfreev (priv->manpaths);
	    priv->manpaths = NULL;
	}
	if (priv->man_secthash) {
	    g_hash_table_destroy (priv->man_secthash);
	    priv->man_secthash = NULL;
	}
	if (priv->man_manhash) {
	    g_hash_table_destroy (priv->man_manhash);
	    priv->man_manhash = NULL;
	}
#endif
	if (priv->toc_doc) {
	    xmlFreeDoc (priv->toc_doc);
	    priv->toc_doc = NULL;
	}
	if (priv->unique_hash) {
	    g_hash_table_destroy (priv->unique_hash);
	    priv->unique_hash = NULL;
	}
	if (priv->category_hash) {
	    g_hash_table_destroy (priv->category_hash);
	    priv->category_hash = NULL;
	}
	if (priv->parser) {
	    xmlFreeParserCtxt (priv->parser);
	    priv->parser = NULL;
	}
	if (priv->stylesheet) {
	    xsltFreeStylesheet (priv->stylesheet);
	    priv->stylesheet = NULL;
	}
	if (priv->transformContext) {
	    xsltFreeTransformContext (priv->transformContext);
	    priv->transformContext = NULL;
	}
	g_free (priv);
	pager->priv = NULL;
    }

    G_OBJECT_CLASS (parent_class)->dispose (object);
}

/******************************************************************************/

void
yelp_toc_pager_init (void)
{
    YelpDocInfo *doc_info;

    doc_info = yelp_doc_info_get ("x-yelp-toc:");
    
    toc_pager = (YelpTocPager *) g_object_new (YELP_TYPE_TOC_PAGER,
					       "document-info", doc_info,
					       NULL);

    yelp_pager_start (YELP_PAGER (toc_pager));
}

YelpTocPager *
yelp_toc_pager_get (void)
{
    return toc_pager;
}

void
yelp_toc_pager_pause (YelpTocPager *pager)
{
    g_return_if_fail (pager != NULL);

    d (g_print ("yelp_toc_pager_pause\n"));
    d (g_print ("  pause_caunt = %i\n", pager->priv->pause_count + 1));

    pager->priv->pause_count = pager->priv->pause_count + 1;
}

void
yelp_toc_pager_unpause (YelpTocPager *pager)
{
    g_return_if_fail (pager != NULL);

    d (g_print ("yelp_toc_pager_unpause\n"));
    d (g_print ("  pause_caunt = %i\n", pager->priv->pause_count - 1));

    pager->priv->pause_count = pager->priv->pause_count - 1;
    if (pager->priv->pause_count < 0) {
	g_warning (_("YelpTocPager: Pause count is negative."));
	pager->priv->pause_count = 0;
    }

    if (pager->priv->pause_count < 1 && !pager->priv->idle_id) {
	pager->priv->idle_id = g_idle_add_full (G_PRIORITY_LOW,
						(GSourceFunc) toc_process_pending,
						pager,
						NULL);
    }
}

/******************************************************************************/

static void
toc_pager_error (YelpPager *pager)
{
    d (g_print ("toc_pager_error\n"));
    yelp_pager_set_state (pager, YELP_PAGER_STATE_ERROR);
}

static void
toc_pager_cancel (YelpPager *pager)
{
    YelpTocPagerPriv *priv = YELP_TOC_PAGER (pager)->priv;

    d (g_print ("toc_pager_cancel\n"));
    yelp_pager_set_state (pager, YELP_PAGER_STATE_INVALID);

    priv->cancel = TRUE;
}

static void
toc_pager_finish (YelpPager   *pager)
{
    d (g_print ("toc_pager_finish\n"));
    yelp_pager_set_state (pager, YELP_PAGER_STATE_FINISHED);
}

static gboolean
toc_pager_process (YelpPager *pager)
{
    YelpTocPagerPriv *priv = YELP_TOC_PAGER (pager)->priv;

    d (g_print ("toc_pager_process\n"));

    yelp_pager_set_state (pager, YELP_PAGER_STATE_PARSING);
    g_signal_emit_by_name (pager, "parse");

    /* Set it running */
    yelp_pager_set_state (pager, YELP_PAGER_STATE_RUNNING);
    g_signal_emit_by_name (pager, "start");

    priv->cancel = FALSE;
    priv->process_i = 0;
    priv->pending_func = (ProcessFunction) process_read_menu;

    if (priv->idle_id)
	g_source_remove (priv->idle_id);
    priv->idle_id = g_idle_add_full (G_PRIORITY_LOW,
				     (GSourceFunc) toc_process_pending,
				     pager,
				     NULL);
    return FALSE;
}

static const gchar *
toc_pager_resolve_frag (YelpPager *pager, const gchar *frag_id)
{
    if (!frag_id)
	return "index";
    else
	return frag_id;
}

static GtkTreeModel *
toc_pager_get_sections (YelpPager *pager)
{
    return NULL;
}

/******************************************************************************/

static gboolean
toc_process_pending (YelpTocPager *pager)
{
    gboolean readd;
    YelpTocPagerPriv *priv = pager->priv;
    static const ProcessFunction process_funcs[] = {
	process_read_menu,
	process_read_scrollkeeper,
	process_omf_pending,
	process_xslt,
#ifdef ENABLE_MAN
	process_mandir_pending,
	process_xslt,
#endif
#ifdef ENABLE_INFO
	process_info_dir_pending,
	process_info_pending,
#endif
	NULL
    };

    if (priv->cancel || !priv->pending_func) {
	priv->idle_id = 0;
	return FALSE;
    }

    readd = priv->pending_func (pager);

    if (!readd)
	priv->pending_func = process_funcs[++priv->process_i];

    if (priv->pending_func == NULL) {
	priv->idle_id = 0;
	if (!priv->cancel && yelp_pager_get_state (YELP_PAGER (pager)) < YELP_PAGER_STATE_ERROR)
	    g_signal_emit_by_name (pager, "finish");
	return FALSE;
    }

    if (priv->pause_count < 1)
	return TRUE;

    priv->idle_id = 0;
    return FALSE;
}

/** process_read_scrollkeeper *************************************************/

static void
sk_startElement (void           *pager,
		 const xmlChar  *name,
		 const xmlChar **attrs)
{
    YelpTocPagerPriv *priv = YELP_TOC_PAGER (pager)->priv;
    if (xmlStrEqual((const xmlChar*) name, BAD_CAST "docomf"))
	priv->sk_docomf = TRUE;
}

static void
sk_endElement (void          *pager,
	       const xmlChar *name)
{
    YelpTocPagerPriv *priv = YELP_TOC_PAGER (pager)->priv;
    if (xmlStrEqual((const xmlChar*) name, BAD_CAST "docomf"))
	priv->sk_docomf = FALSE;
}

static void
sk_characters (void          *pager,
	       const xmlChar *ch,
	       int            len)
{
    gchar *omf;
    YelpTocPagerPriv *priv = YELP_TOC_PAGER (pager)->priv;

    if (priv->sk_docomf) {
	omf = g_strndup ((const char*) ch, len);
	priv->omf_pending = g_slist_prepend (priv->omf_pending, omf);
    }
}

static gboolean
process_read_scrollkeeper (YelpTocPager *pager)
{
    gchar  *content_list = NULL;
    gchar  *sk_stderr = NULL;
    const gchar *lang;
    gchar  *prog;
    gchar  *argv[3];
    gint    exit_status = -1;
    static xmlSAXHandler sk_sax_handler;

    const gchar * const * langs = g_get_language_names ();
    if (langs && langs[0])
	lang = langs[0];
    else
	lang = "C";

    prog = g_find_program_in_path ("scrollkeeper-get-content-list");
    if (!prog) {
	gchar *fallback = g_build_filename (BINDIR, "scrollkeeper-get-content-list", NULL);
	if (g_file_test (fallback, G_FILE_TEST_IS_EXECUTABLE))
	    prog = fallback;
	else
	    g_free (fallback);
    }

    if (prog) {
	argv[0] = prog;
	argv[1] = (gchar *) lang;
	argv[2] = NULL;

	if (g_spawn_sync (NULL, argv, NULL, 0, NULL, NULL,
			  &content_list, &sk_stderr, &exit_status, NULL) &&
	    exit_status == 0 && content_list) {
	    content_list = g_strstrip (content_list);
	    if (*content_list != '\0') {
		if (!sk_sax_handler.startElement) {
		    sk_sax_handler.startElement = sk_startElement;
		    sk_sax_handler.endElement   = sk_endElement;
		    sk_sax_handler.characters   = sk_characters;
		    sk_sax_handler.initialized  = TRUE;
		}
		G_GNUC_BEGIN_IGNORE_DEPRECATIONS
		xmlSAXUserParseFile (&sk_sax_handler, pager, content_list);
		G_GNUC_END_IGNORE_DEPRECATIONS
	    }
	}
    }

    g_free (content_list);
    g_free (sk_stderr);
    g_free (prog);
    return FALSE;
}

/** process_omf_pending *******************************************************/

static gboolean
process_omf_pending (YelpTocPager *pager)
{
    GSList  *first = NULL;
    gchar   *file  = NULL;
    gchar   *id    = NULL;

    xmlDocPtr          omf_doc    = NULL;
    xmlXPathContextPtr omf_xpath  = NULL;
    xmlXPathObjectPtr  omf_url    = NULL;
    xmlXPathObjectPtr  omf_title  = NULL;
    xmlXPathObjectPtr  omf_description = NULL;
    xmlXPathObjectPtr  omf_category    = NULL;
    xmlXPathObjectPtr  omf_language    = NULL;
    xmlXPathObjectPtr  omf_seriesid    = NULL;

    YelpDocInfo *doc_info;
    YelpDocInfo *doc_old;

    YelpTocPagerPriv *priv  = YELP_TOC_PAGER (pager)->priv;

    first = priv->omf_pending;
    if (!first)
	goto done;
    priv->omf_pending = g_slist_remove_link (priv->omf_pending, first);
    file = (gchar *) first->data;
    if (!file || !g_str_has_suffix (file, ".omf"))
	goto done;

    omf_doc = xmlCtxtReadFile (priv->parser, (const char *) file, NULL,
			       XML_PARSE_NOBLANKS | XML_PARSE_NOCDATA  |
			       XML_PARSE_NOENT    | XML_PARSE_NOERROR  |
			       XML_PARSE_NONET    );
    if (!omf_doc) {
	g_warning (_("Could not load the OMF file '%s'."), file);
	goto done;
    }

    omf_xpath = xmlXPathNewContext (omf_doc);
    omf_url =
	xmlXPathEvalExpression (BAD_CAST "string(/omf/resource/identifier/@url)", omf_xpath);
    omf_title =
	xmlXPathEvalExpression (BAD_CAST "string(/omf/resource/title)", omf_xpath);
    omf_description =
	xmlXPathEvalExpression (BAD_CAST "string(/omf/resource/description)", omf_xpath);
    omf_category =
	xmlXPathEvalExpression (BAD_CAST "string(/omf/resource/subject/@category)", omf_xpath);
    omf_language =
	xmlXPathEvalExpression (BAD_CAST "string(/omf/resource/language/@code)", omf_xpath);
    omf_seriesid =
	xmlXPathEvalExpression (BAD_CAST "string(/omf/resource/relation/@seriesid)", omf_xpath);

    doc_info = yelp_doc_info_get ((const char*) omf_url->stringval);
    if (!doc_info)
	goto done;
    yelp_doc_info_set_title (doc_info, (gchar *) omf_title->stringval);
    yelp_doc_info_set_language (doc_info, (gchar *) omf_language->stringval);
    yelp_doc_info_set_category (doc_info, (gchar *) omf_category->stringval);
    yelp_doc_info_set_description (doc_info, (gchar *) omf_description->stringval);

    id = g_strconcat ("scrollkeeper.", (gchar *) omf_seriesid->stringval, NULL);
    yelp_doc_info_set_id (doc_info, id);

    doc_old = g_hash_table_lookup (priv->unique_hash, id);

    if (doc_old) {
	if (yelp_doc_info_cmp_language (doc_info, doc_old) < 0) {
	    toc_remove_doc_info (YELP_TOC_PAGER (pager), doc_old);
	    toc_add_doc_info (YELP_TOC_PAGER (pager), doc_info);
	}
    } else {
	toc_add_doc_info (YELP_TOC_PAGER (pager), doc_info);
    }

 done:
    if (omf_url)
	xmlXPathFreeObject (omf_url);
    if (omf_title)
	xmlXPathFreeObject (omf_title);
    if (omf_description)
	xmlXPathFreeObject (omf_description);
    if (omf_category)
	xmlXPathFreeObject (omf_category);
    if (omf_language)
	xmlXPathFreeObject (omf_language);
    if (omf_seriesid)
	xmlXPathFreeObject (omf_seriesid);

    if (omf_doc)
	xmlFreeDoc (omf_doc);
    if (omf_xpath)
	xmlXPathFreeContext (omf_xpath);

    g_free (id);
    g_free (file);
    g_slist_free_1 (first);

    if (priv->omf_pending)
	return TRUE;
    else
	return FALSE;
}

#ifdef ENABLE_MAN
static gboolean
process_mandir_pending (YelpTocPager *pager)
{
    xmlNodePtr tmp;
    gchar *manpath = NULL;
    gchar *man_err = NULL;

    gchar *dirname = NULL;
    const gchar *filename;
    GDir  *dir;

    const gchar * const * langs = g_get_language_names ();

    YelpTocPagerPriv *priv  = YELP_TOC_PAGER (pager)->priv;

    if (!priv->toc_doc) {
	xmlXPathContextPtr xpath;
	xmlXPathObjectPtr  obj;
	gchar *man_xml;
	gint i;

	man_xml = yelp_settings_get_data_file ("man.xml");
	priv->toc_doc = xmlCtxtReadFile (priv->parser, man_xml, NULL,
					 XML_PARSE_NOBLANKS | XML_PARSE_NOCDATA  |
					 XML_PARSE_NOENT    | XML_PARSE_NOERROR  |
					 XML_PARSE_NONET    );
	g_free (man_xml);
	if (!priv->toc_doc)
	    return FALSE;

	priv->man_secthash = g_hash_table_new_full (g_str_hash, g_str_equal,
						    (GDestroyNotify) xmlFree, NULL);

	xpath = xmlXPathNewContext (priv->toc_doc);
	obj = xmlXPathEvalExpression (BAD_CAST "//toc", xpath);
	if (obj && obj->nodesetval) {
	    for (i = 0; i < obj->nodesetval->nodeNr; i++) {
		xmlNodePtr node = obj->nodesetval->nodeTab[i];
		xmlChar *sect = xmlGetProp (node, BAD_CAST "sect");
		if (sect)
		    g_hash_table_insert (priv->man_secthash, sect, node);

		xml_trim_titles (node);
	    }
	}
	if (obj)
	    xmlXPathFreeObject (obj);
	xmlXPathFreeContext (xpath);
    }

    if (priv->langs_i == 0 && priv->manpaths_i == 0) {
	if (priv->man_manhash)
	    g_hash_table_destroy (priv->man_manhash);
	priv->man_manhash = g_hash_table_new_full (g_str_hash, g_str_equal,
						   g_free,     NULL);
    }

    if (!priv->manpaths) {
	const gchar *env_manp = g_getenv ("MANPATH");
	if (env_manp != NULL) {
	    manpath = g_strdup (env_manp);
	} else {
	    g_spawn_command_line_sync ("manpath", &manpath, &man_err, NULL, NULL);
	    g_free (man_err);
	}

	if (manpath) {
	    g_strstrip (manpath);
	    if (*manpath != '\0')
		priv->manpaths = g_strsplit (manpath, G_SEARCHPATH_SEPARATOR_S, -1);
	    g_free (manpath);
	}

	if (!priv->manpaths || priv->manpaths[0] == NULL) {
	    g_strfreev (priv->manpaths);
	    priv->manpaths = NULL;
	    if (priv->man_manhash) {
		g_hash_table_destroy (priv->man_manhash);
		priv->man_manhash = NULL;
	    }
	    if (priv->man_secthash) {
		g_hash_table_destroy (priv->man_secthash);
		priv->man_secthash = NULL;
	    }
	    return FALSE;
	}
    }

    if (g_str_equal (langs[priv->langs_i], "C"))
	dirname = g_build_filename (priv->manpaths[priv->manpaths_i],
				    mandirs[priv->mandirs_i],
				    NULL);
    else
	dirname = g_build_filename (priv->manpaths[priv->manpaths_i],
				    langs[priv->langs_i],
				    mandirs[priv->mandirs_i],
				    NULL);
    dir = g_dir_open (dirname, 0, NULL);
    if (dir) {
	while ((filename = g_dir_read_name (dir))) {
	    gchar *c1 = NULL, *c2 = NULL, *manname, *mansect, *manman;

	    c1 = g_strrstr (filename, ".bz2");
	    if (c1 && strlen (c1) != 4)
		c1 = NULL;

	    if (!c1) {
		c1 = g_strrstr (filename, ".gz");
		if (c1 && strlen (c1) != 3)
		    c1 = NULL;
	    }

	    if (c1)
		c2 = g_strrstr_len (filename, c1 - filename, ".");
	    else
		c2 = g_strrstr (filename, ".");

	    if (c2) {
		manname = g_strndup (filename, (gsize) (c2 - filename));
		if (c1)
		    mansect = g_strndup (c2 + 1, (gsize) (c1 - c2 - 1));
		else
		    mansect = g_strdup (c2 + 1);
	    } else {
		mansect = g_strdup (mandirs[priv->mandirs_i] + 3);
		if (c1)
		    manname = g_strndup (filename, (gsize) (c1 - filename));
		else
		    manname = g_strdup (filename);
	    }

	    manman = g_strconcat (manname, ".", mansect, NULL);

	    if (g_hash_table_lookup (priv->man_manhash, manman) == NULL) {
		tmp = g_hash_table_lookup (priv->man_secthash, mansect);
		if (tmp == NULL && strlen (mansect) > 1) {
		    gchar *mansect0 = g_strndup (mansect, 1);
		    tmp = g_hash_table_lookup (priv->man_secthash, mansect0);
		    g_free (mansect0);
		}

		if (tmp) {
		    gchar *tooltip, *url_full, *url_short;
		    YelpDocInfo *info;

		    url_full = g_strconcat ("man:", dirname, "/", filename, NULL);
		    url_short = g_strconcat ("man:", manname, ".", mansect, NULL);
		    info = yelp_doc_info_get (url_full);

		    if (info) {
			yelp_doc_info_add_uri (info, url_short, YELP_URI_TYPE_MAN);
			tmp = xmlNewChild (tmp, NULL, BAD_CAST "doc", NULL);
			xmlNewNsProp (tmp, NULL, BAD_CAST "href", BAD_CAST url_full);

			xmlNewChild (tmp, NULL, BAD_CAST "title", BAD_CAST manname);
			tooltip = g_strdup_printf (_("Read man page for %s"), manname);
			xmlNewChild (tmp, NULL, BAD_CAST "tooltip", BAD_CAST tooltip);
			g_free (tooltip);
		    }

		    g_free (url_full);
		    g_free (url_short);
		} else {
		    g_warning ("Could not locate section %s for %s\n",
			       mansect, manman);
		}

		g_hash_table_insert (priv->man_manhash, g_strdup (manman), priv);
	    }

	    g_free (manman);
	    g_free (manname);
	    g_free (mansect);
	}
	g_dir_close (dir);
    }

    g_free (dirname);

    priv->manpaths_i++;
    if (priv->manpaths[priv->manpaths_i] == NULL) {
	priv->manpaths_i = 0;
	priv->langs_i++;
    }
    if (langs[priv->langs_i] == NULL) {
	priv->langs_i = 0;
	priv->mandirs_i++;
	if (priv->man_manhash) {
	    g_hash_table_destroy (priv->man_manhash);
	    priv->man_manhash = NULL;
	}
    }
    if (mandirs[priv->mandirs_i] == NULL) {
	if (priv->manpaths) {
	    g_strfreev (priv->manpaths);
	    priv->manpaths = NULL;
	}
	if (priv->man_secthash) {
	    g_hash_table_destroy (priv->man_secthash);
	    priv->man_secthash = NULL;
	}
	return FALSE;
    }

    return TRUE;
}
#endif /* ENABLE_MAN */

#ifdef ENABLE_INFO
static gboolean
process_info_dir_pending (YelpTocPager *pager)
{
    return FALSE;
}

static gboolean
process_info_pending (YelpTocPager *pager)
{
    return FALSE;
}
#endif /* ENABLE_INFO */

static gboolean
process_read_menu (YelpTocPager *pager)
{
    xmlTextReaderPtr   reader;
    xmlXPathContextPtr xpath;
    xmlXPathObjectPtr  obj;
    GError  *error = NULL;
    gchar   *toc_xml;
    gchar   *sk_xml;
    gint i, ret;

    YelpTocPagerPriv *priv = pager->priv;

    toc_xml = yelp_settings_get_data_file ("toc.xml");
    priv->toc_doc = xmlCtxtReadFile (priv->parser, toc_xml, NULL,
				     XML_PARSE_NOBLANKS | XML_PARSE_NOCDATA  |
				     XML_PARSE_NOENT    | XML_PARSE_NOERROR  |
				     XML_PARSE_NONET    );
    if (!priv->toc_doc) {
	g_set_error (&error, YELP_ERROR, YELP_ERROR_NO_TOC,
		     _("The table of contents could not be loaded. The file "
		       "‘%s’ is either missing or is not well-formed XML."),
		     toc_xml);
	g_free (toc_xml);
	yelp_pager_error (YELP_PAGER (pager), error);
	priv->cancel = TRUE;
	return FALSE;
    }
    g_free (toc_xml);

    xpath = xmlXPathNewContext (priv->toc_doc);
    obj = xmlXPathEvalExpression (BAD_CAST "//toc", xpath);
    if (obj && obj->nodesetval) {
	for (i = 0; i < obj->nodesetval->nodeNr; i++) {
	    xmlNodePtr node = obj->nodesetval->nodeTab[i];
	    xmlChar *icon = NULL;

#ifdef ENABLE_MAN
	    xmlChar *id = xmlGetProp (node, BAD_CAST "id");
	    if (id && !xmlStrcmp (id, BAD_CAST "index")) {
		xmlNodePtr new = xmlNewChild (node, NULL, BAD_CAST "toc", NULL);
		xmlNewNsProp (new, NULL, BAD_CAST "id", BAD_CAST "Man");
		xmlNewChild (new, NULL, BAD_CAST "title", BAD_CAST _("Man Pages"));
	    }
	    xmlFree (id);
#endif

	    xml_trim_titles (node);

	    icon = xmlGetProp (node, BAD_CAST "icon");
	    if (icon) {
		GtkIconInfo *info;
		GtkIconTheme *theme =
		    (GtkIconTheme *) yelp_settings_get_icon_theme ();
		info = gtk_icon_theme_lookup_icon (theme, (const char*) icon, 48, 0);
		if (info) {
		    xmlNodePtr new = xmlNewChild (node, NULL, BAD_CAST "icon", NULL);
		    xmlNewNsProp (new, NULL, BAD_CAST "file", BAD_CAST gtk_icon_info_get_filename (info));
		    gtk_icon_info_free (info);
		}
	    }
	    xmlFree (icon);
	}
    }
    if (obj)
	xmlXPathFreeObject (obj);

    sk_xml = yelp_settings_get_data_file ("scrollkeeper.xml");
    reader = xmlReaderForFile (sk_xml, NULL,
			       XML_PARSE_NOBLANKS | XML_PARSE_NOCDATA  |
			       XML_PARSE_NOENT    | XML_PARSE_NOERROR  |
			       XML_PARSE_NONET    );
    g_free (sk_xml);
    if (reader) {
	ret = xmlTextReaderRead (reader);
	while (ret == 1) {
	    if (!xmlStrcmp (xmlTextReaderConstLocalName (reader),
			    BAD_CAST "toc")) {
		xmlChar *id = xmlTextReaderGetAttribute (reader, BAD_CAST "id");
		xmlNodePtr node = NULL;
		gchar *xpath_s;

		if (!id) {
		    ret = xmlTextReaderRead (reader);
		    continue;
		}

		xpath_s = g_strdup_printf ("//toc[@id = '%s']", (const gchar *) id);
		obj = xmlXPathEvalExpression (BAD_CAST xpath_s, xpath);
		g_free (xpath_s);

		if (obj && obj->nodesetval && obj->nodesetval->nodeNr > 0)
		    node = obj->nodesetval->nodeTab[0];
		if (obj)
		    xmlXPathFreeObject (obj);

		ret = xmlTextReaderRead (reader);
		while (ret == 1) {
		    if (!xmlStrcmp (xmlTextReaderConstLocalName (reader),
				    BAD_CAST "subject")) {
			xmlChar *cat = xmlTextReaderGetAttribute (reader, BAD_CAST "category");
			if (cat && node) {
			    g_hash_table_insert (priv->category_hash,
						 g_strdup ((const gchar *) cat),
						 node);
			}
			xmlFree (cat);
		    }
		    else if (!xmlStrcmp (xmlTextReaderConstLocalName (reader),
					 BAD_CAST "toc")) {
			break;
		    }
		    ret = xmlTextReaderRead (reader);
		}

		xmlFree (id);
		ret = xmlTextReaderRead (reader);
	    } else {
		ret = xmlTextReaderRead (reader);
	    }
	}
	xmlFreeTextReader (reader);
    }
    xmlXPathFreeContext (xpath);

    return FALSE;
}

static gboolean
process_xslt (YelpTocPager *pager)
{
    GError *error = NULL;
    xmlDocPtr outdoc = NULL;
    YelpTocPagerPriv *priv = pager->priv;
    gchar **params = NULL;
    gchar *stylesheet_path = NULL;
    gint  params_i = 0;
    gint  params_max = 10;
    GtkIconInfo *info;
    GtkIconTheme *theme = (GtkIconTheme *) yelp_settings_get_icon_theme ();

    if (!priv->toc_doc)
	return FALSE;

    stylesheet_path = yelp_settings_get_data_file (TOC_STYLESHEET);
    priv->stylesheet = xsltParseStylesheetFile (BAD_CAST stylesheet_path);
    if (!priv->stylesheet) {
	g_set_error (&error, YELP_ERROR, YELP_ERROR_PROC,
		     _("The table of contents could not be processed. The "
		       "file ‘%s’ is either missing or is not a valid XSLT "
		       "stylesheet."),
		     stylesheet_path);
	yelp_pager_error (YELP_PAGER (pager), error);
	priv->cancel = TRUE;
	goto done;
    }

    priv->transformContext = xsltNewTransformContext (priv->stylesheet,
						      priv->toc_doc);
    priv->transformContext->_private = pager;
    xsltRegisterExtElement (priv->transformContext,
			    BAD_CAST "document",
			    BAD_CAST YELP_NAMESPACE,
			    (xsltTransformFunction) xslt_yelp_document);

    params = g_new0 (gchar *, params_max);
    yelp_settings_params (&params, &params_i, &params_max);

    if ((params_i + 10) >= params_max - 1) {
	params_max += 10;
	params = g_renew (gchar *, params, params_max);
    }

    info = gtk_icon_theme_lookup_icon (theme, "yelp-icon-big", 192, 0);
    if (info) {
	params[params_i++] = "help_icon";
	params[params_i++] = g_strdup_printf ("\"%s\"",
					      gtk_icon_info_get_filename (info));
	params[params_i++] = "help_icon_size";
	params[params_i++] = g_strdup_printf ("%i",
					      gtk_icon_info_get_base_size (info));
	gtk_icon_info_free (info);
    }

    params[params_i++] = NULL;

    outdoc = xsltApplyStylesheetUser (priv->stylesheet,
				      priv->toc_doc,
				      (const gchar **)params, NULL, NULL,
				      priv->transformContext);

 done:
    g_free (stylesheet_path);
    if (params) {
	for (params_i = 0; params[params_i] != NULL; params_i++)
	    if (params_i % 2 == 1)
		g_free (params[params_i]);
	g_free (params);
    }
    if (outdoc)
	xmlFreeDoc (outdoc);
    if (priv->toc_doc) {
	xmlFreeDoc (priv->toc_doc);
	priv->toc_doc = NULL;
    }
    if (priv->stylesheet) {
	xsltFreeStylesheet (priv->stylesheet);
	priv->stylesheet = NULL;
    }
    if (priv->transformContext) {
	xsltFreeTransformContext (priv->transformContext);
	priv->transformContext = NULL;
    }

    return FALSE;
}

static void
toc_add_doc_info (YelpTocPager *pager, YelpDocInfo *doc_info)
{
    xmlNodePtr node;
    xmlNodePtr new;
    gchar     *uri;
    const gchar *text;

    YelpTocPagerPriv *priv = pager->priv;

    g_hash_table_insert (priv->unique_hash,
			 (gchar *) yelp_doc_info_get_id (doc_info),
			 doc_info);

    node = g_hash_table_lookup (priv->category_hash,
				yelp_doc_info_get_category (doc_info));
    if (!node)
	node = g_hash_table_lookup (priv->category_hash, "General|Other");
    if (!node)
	return;

    uri = yelp_doc_info_get_uri (doc_info, NULL, YELP_URI_TYPE_FILE);
    new = xmlNewChild (node, NULL, BAD_CAST "doc", NULL);
    xmlNewNsProp (new, NULL, BAD_CAST "href", BAD_CAST uri);
    g_free (uri);

    text = yelp_doc_info_get_title (doc_info);
    xmlNewTextChild (new, NULL, BAD_CAST "title", BAD_CAST text);

    text = yelp_doc_info_get_description (doc_info);
    xmlNewTextChild (new, NULL, BAD_CAST "description", BAD_CAST text);
}

static void
toc_remove_doc_info (YelpTocPager *pager, YelpDocInfo *doc_info)
{
    g_hash_table_remove (pager->priv->unique_hash,
			 yelp_doc_info_get_id (doc_info));
}

static void
xslt_yelp_document (xsltTransformContextPtr ctxt,
		    xmlNodePtr              node,
		    xmlNodePtr              inst,
		    xsltStylePreCompPtr     comp)
{
    GError  *error;
    YelpPage *page;
    xmlChar *page_id = NULL;
    xmlChar *page_title = NULL;
    xmlChar *page_buf;
    gint     buf_size;
    YelpPager *pager;
    xsltStylesheetPtr style = NULL;
    const char *old_outfile;
    xmlDocPtr   new_doc = NULL;
    xmlDocPtr   old_doc;
    xmlNodePtr  old_insert;
    xmlNodePtr  cur;

    if (!ctxt || !node || !inst || !comp)
	return;

    pager = (YelpPager *) ctxt->_private;

    page_id = xsltEvalAttrValueTemplate (ctxt, inst,
					 (const xmlChar *) "href",
					 NULL);
    if (page_id == NULL) {
	xsltTransformError (ctxt, NULL, inst,
			    _("No href attribute found on yelp:document"));
	error = NULL;
	yelp_pager_error (pager, error);
	goto done;
    }

    old_outfile = ctxt->outputFile;
    old_doc     = ctxt->output;
    old_insert  = ctxt->insert;
    ctxt->outputFile = (const char *) page_id;

    style = xsltNewStylesheet ();
    if (style == NULL) {
	xsltTransformError (ctxt, NULL, inst,
			    _("Out of memory"));
	error = NULL;
	yelp_pager_error (pager, error);
	goto done;
    }

    style->omitXmlDeclaration = TRUE;

    new_doc = xmlNewDoc (BAD_CAST "1.0");
    new_doc->charset = XML_CHAR_ENCODING_UTF8;
    new_doc->dict = ctxt->dict;
    xmlDictReference (new_doc->dict);

    ctxt->output = new_doc;
    ctxt->insert = (xmlNodePtr) new_doc;

    xsltApplyOneTemplate (ctxt, node, inst->children, NULL, NULL);

    xsltSaveResultToString (&page_buf, &buf_size, new_doc, style);

    ctxt->outputFile = old_outfile;
    ctxt->output     = old_doc;
    ctxt->insert     = old_insert;

    for (cur = node->children; cur; cur = cur->next) {
	if (!xmlStrcmp (cur->name, BAD_CAST "title")) {
	    page_title = xmlNodeGetContent (cur);
	    break;
	}
    }

    page = g_new0 (YelpPage, 1);

    if (page_id) {
	page->page_id = g_strdup ((const gchar *) page_id);
	xmlFree (page_id);
	page_id = NULL;
    }
    if (page_title) {
	page->title = g_strdup ((const gchar *) page_title);
	xmlFree (page_title);
    } else {
	page->title = g_strdup (_("Help Contents"));
    }
    page->contents = (char*) page_buf;

    cur = xmlDocGetRootElement (new_doc);
    for (cur = cur ? cur->children : NULL; cur; cur = cur->next) {
	if (!xmlStrcmp (cur->name, (xmlChar *) "head")) {
	    for (cur = cur->children; cur; cur = cur->next) {
		if (!xmlStrcmp (cur->name, (xmlChar *) "link")) {
		    xmlChar *rel = xmlGetProp (cur, BAD_CAST "rel");
		    xmlChar *href = NULL;

		    if (!xmlStrcmp (rel, (xmlChar *) "Previous")) {
			href = xmlGetProp (cur, BAD_CAST "href");
			page->prev_id = g_strdup ((const gchar *) href);
		    } else if (!xmlStrcmp (rel, (xmlChar *) "Next")) {
			href = xmlGetProp (cur, BAD_CAST "href");
			page->next_id = g_strdup ((const gchar *) href);
		    } else if (!xmlStrcmp (rel, (xmlChar *) "Top")) {
			href = xmlGetProp (cur, BAD_CAST "href");
			page->toc_id = g_strdup ((const gchar *) href);
		    }

		    xmlFree (href);
		    xmlFree (rel);
		}
	    }
	    break;
	}
    }

    yelp_pager_add_page (pager, page);
    g_signal_emit_by_name (pager, "page", page->page_id);

 done:
    if (page_id)
	xmlFree (page_id);
    if (new_doc)
	xmlFreeDoc (new_doc);
    if (style)
	xsltFreeStylesheet (style);
}

static void
xml_trim_titles (xmlNodePtr node)
{
    xmlNodePtr cur, keep = NULL;
    xmlChar *keep_lang = NULL;
    int j, keep_pri = INT_MAX;

    const gchar * const * langs = g_get_language_names ();

    for (cur = node->children; cur; cur = cur->next) {
	if (!xmlStrcmp (cur->name, BAD_CAST "title")) {
	    xmlChar *cur_lang = NULL;
	    int cur_pri = INT_MAX;
	    cur_lang = xmlNodeGetLang (cur);
	    if (cur_lang) {
		for (j = 0; langs[j]; j++) {
		    if (g_str_equal ((const gchar *) cur_lang, langs[j])) {
			cur_pri = j;
			break;
		    }
		}
	    } else {
		cur_pri = INT_MAX - 1;
	    }
	    if (cur_pri <= keep_pri) {
		if (keep_lang)
		    xmlFree (keep_lang);
		keep_lang = cur_lang;
		keep_pri = cur_pri;
		keep = cur;
	    } else {
		xmlFree (cur_lang);
	    }
	}
    }
    cur = node->children;
    while (cur) {
	xmlNodePtr this = cur;
	cur = cur->next;
	if (!xmlStrcmp (this->name, BAD_CAST "title")) {
	    if (this != keep) {
		xmlUnlinkNode (this);
		xmlFreeNode (this);
	    }
	}
    }
    xmlFree (keep_lang);
}
