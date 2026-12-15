/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 4 -*- */
/*
 * Copyright (C) 2001-2002 Mikael Hallendal <micke@imendio.com>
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
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <string.h>
#include <libgnomevfs/gnome-vfs.h>
#include <libgtkhtml/gtkhtml.h>
#include <libgtkhtml/css/cssmatcher.h>
#include <libgtkhtml/css/cssparser.h>
#include <libgtkhtml/css/cssstylesheet.h>
#include <libgtkhtml/layout/htmlboxtext.h>
#include <libgtkhtml/view/htmlevent.h>
#include <libgtkhtml/view/htmlselection.h>

#include "yelp-html.h"
#include "yelp-marshal.h"
#include "yelp-settings.h"
#include "yelp-utils.h"

#ifdef YELP_DEBUG
#define d(x) x
#else
#define d(x)
#endif

#define BUFFER_SIZE 16384
#define ADJUSTMENT_TIMEOUT_INTERVAL 50

typedef struct {
    HtmlBox *box;
    gint     char_len;
} YelpHtmlFindBox;

struct _YelpHtmlPriv {
    GtkWidget      *scrolled;
    HtmlView       *view;
    HtmlDocument   *doc;

    gchar          *base_uri;
    gchar          *anchor;
    guint           anchor_timeout_id;

    CssStylesheet  *user_stylesheet;
    guint           font_handler;
    guint           color_handler;
    guint           a11y_handler;

    GList          *find_list;
    GList          *find_elem;
    gint            find_match_start;
    gint            find_match_end;
    gboolean        find_has_match;
    gchar          *find_str;
};

enum {
    URI_SELECTED,
    TITLE_CHANGED,
    POPUPMENU_REQUESTED,
    LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

static void     yelp_html_dispose         (GObject       *object);
static void     yelp_html_finalize        (GObject       *object);

static void     html_apply_user_stylesheet (YelpHtml     *html,
					    gboolean      restyle);
static void     html_settings_style_cb    (gpointer       data);
static void     html_settings_a11y_cb     (gpointer       data);
static void     html_clear_find_data      (YelpHtml      *html);

G_DEFINE_TYPE (YelpHtml, yelp_html, G_TYPE_OBJECT)

static gboolean
uri_has_scheme (const gchar *uri)
{
    const gchar *p;

    if (!uri || !g_ascii_isalpha (uri[0]))
	return FALSE;

    for (p = uri + 1; *p != '\0'; p++) {
	if (*p == ':')
	    return TRUE;
	if (!g_ascii_isalnum (*p) && *p != '+' && *p != '-' && *p != '.')
	    return FALSE;
    }

    return FALSE;
}

static gchar *
resolve_uri (const gchar *base_uri, const gchar *ref)
{
    if (!ref || *ref == '\0')
	return NULL;

    if (ref[0] == '/')
	return gnome_vfs_get_uri_from_local_path (ref);

    if (uri_has_scheme (ref))
	return g_strdup (ref);

    if (ref[0] == '#') {
	if (base_uri && *base_uri != '\0') {
	    const gchar *hash = strchr (base_uri, '#');
	    gsize base_len = hash ? (gsize) (hash - base_uri) : strlen (base_uri);
	    gchar *prefix = g_strndup (base_uri, base_len);
	    gchar *resolved = g_strconcat (prefix, ref, NULL);
	    g_free (prefix);
	    return resolved;
	}
	return g_strdup (ref);
    }

    if (base_uri && *base_uri != '\0') {
	gchar *resolved = yelp_uri_get_relative (base_uri, ref);
	if (resolved)
	    return resolved;
    }

    return g_strdup (ref);
}

static void
append_css_escaped_font_family (GString *css, const gchar *family)
{
    const gchar *p;

    g_string_append_c (css, '"');
    for (p = family; *p != '\0'; p++) {
	if (*p == '"' || *p == '\\')
	    g_string_append_c (css, '\\');
	g_string_append_c (css, *p);
    }
    g_string_append_c (css, '"');
}

static void
append_css_font_decls (GString *css, const gchar *font_str)
{
    PangoFontDescription *desc;
    const gchar *family;
    gint size;

    if (!font_str || *font_str == '\0')
	return;

    desc = pango_font_description_from_string (font_str);
    if (!desc)
	return;

    family = pango_font_description_get_family (desc);
    if (family && *family != '\0') {
	g_string_append (css, " font-family: ");
	append_css_escaped_font_family (css, family);
	g_string_append (css, ";");
    }

    size = pango_font_description_get_size (desc);
    if (size > 0) {
	gchar numbuf[G_ASCII_DTOSTR_BUF_SIZE];
	gdouble value = (gdouble) size / (gdouble) PANGO_SCALE;
	g_ascii_formatd (numbuf, sizeof (numbuf), "%.2f", value);
	g_string_append_printf (css, " font-size: %s%s;",
				numbuf,
				pango_font_description_get_size_is_absolute (desc) ? "px" : "pt");
    }

    pango_font_description_free (desc);
}

static HtmlStyleChange
restyle_dom_node (HtmlDocument *document, DomNode *node)
{
    HtmlStyle *parent_style;
    HtmlStyle *new_style;
    HtmlStyleChange style_change = HTML_STYLE_CHANGE_NONE;

    if (!node || !node->style ||
	node->xmlnode->type == XML_HTML_DOCUMENT_NODE ||
	node->xmlnode->type == XML_DOCUMENT_NODE ||
	node->xmlnode->type == XML_DTD_NODE)
	return HTML_STYLE_CHANGE_NONE;

    parent_style = node->xmlnode->parent ? dom_Node__get_parentNode (node)->style : NULL;

    if (node->xmlnode->type == XML_TEXT_NODE) {
	if (parent_style) {
	    html_style_ref (parent_style);
	    if (node->style)
		html_style_unref (node->style);
	    node->style = parent_style;
	}
	return HTML_STYLE_CHANGE_NONE;
    }

    new_style = css_matcher_get_style (document, parent_style, node->xmlnode, NULL);
    style_change = html_style_compare (node->style, new_style);

    if (style_change != HTML_STYLE_CHANGE_NONE) {
	html_style_ref (new_style);
	html_style_unref (node->style);
	node->style = new_style;
    } else {
	html_style_unref (new_style);
    }

    for (DomNode *child = dom_Node__get_firstChild (node);
	 child != NULL;
	 child = dom_Node__get_nextSibling (child)) {
	HtmlStyleChange child_change = restyle_dom_node (document, child);
	if (child_change > style_change)
	    style_change = child_change;
    }

    return style_change;
}

static void
html_apply_user_stylesheet (YelpHtml *html, gboolean restyle)
{
    YelpHtmlPriv *priv = html->priv;
    GString *css;
    gchar *var_font;
    gchar *fixed_font;
    const gchar *text_color;
    const gchar *bg_color;
    const gchar *link_color;
    CssStylesheet *sheet;

    if (!priv->doc)
	return;

    if (priv->user_stylesheet) {
	priv->doc->stylesheets = g_slist_remove (priv->doc->stylesheets,
						 priv->user_stylesheet);
	css_stylesheet_destroy (priv->user_stylesheet);
	priv->user_stylesheet = NULL;
    }

    css = g_string_new (NULL);
    text_color = yelp_settings_get_color (YELP_COLOR_TEXT);
    bg_color   = yelp_settings_get_color (YELP_COLOR_BACKGROUND);
    link_color = yelp_settings_get_color (YELP_COLOR_ANCHOR);
    var_font   = yelp_settings_get_font (YELP_FONT_VARIABLE);
    fixed_font = yelp_settings_get_font (YELP_FONT_FIXED);

    g_string_append (css, "body {");
    if (text_color && *text_color != '\0')
	g_string_append_printf (css, " color: %s;", text_color);
    if (bg_color && *bg_color != '\0')
	g_string_append_printf (css, " background-color: %s;", bg_color);
    append_css_font_decls (css, var_font);
    g_string_append (css, " }\n");

    if (link_color && *link_color != '\0')
	g_string_append_printf (css, "a { color: %s; }\n", link_color);

    g_string_append (css, "pre, code, tt, kbd, samp {");
    append_css_font_decls (css, fixed_font);
    g_string_append (css, " }\n");

    g_free (var_font);
    g_free (fixed_font);

    sheet = css_parser_parse_stylesheet (css->str, (gint) css->len);
    g_string_free (css, TRUE);

    if (sheet) {
	priv->user_stylesheet = sheet;
	/* Prepend so author stylesheets override user defaults where specified. */
	priv->doc->stylesheets = g_slist_prepend (priv->doc->stylesheets, sheet);
    }

    if (restyle && priv->doc->dom_document) {
	DomElement *root = dom_Document__get_documentElement (priv->doc->dom_document);
	if (root) {
	    HtmlStyleChange change = restyle_dom_node (priv->doc, DOM_NODE (root));
	    if (change != HTML_STYLE_CHANGE_NONE)
		g_signal_emit_by_name (priv->doc, "style_updated", DOM_NODE (root), change);
	}
    }
}

static void
html_settings_style_cb (gpointer data)
{
    YelpHtml *html = YELP_HTML (data);

    html_apply_user_stylesheet (html, TRUE);
}

static void
html_settings_a11y_cb (gpointer data)
{
    YelpHtml *html = YELP_HTML (data);

    if (html->priv->view)
	g_object_set (html->priv->view,
		      "caret-enabled", yelp_settings_get_caret (),
		      NULL);
}

static void
html_url_requested_cb (HtmlDocument *doc,
		       const gchar  *url,
		       HtmlStream   *stream,
		       gpointer      data)
{
    YelpHtml *html = YELP_HTML (data);
    YelpHtmlPriv *priv = html->priv;
    gchar *resolved;
    GnomeVFSHandle *handle = NULL;
    GnomeVFSResult result;
    gchar buffer[BUFFER_SIZE];
    GnomeVFSFileSize read_len = 0;

    d (g_print ("html_url_requested_cb: %s\n", url));

    resolved = resolve_uri (priv->base_uri, url);
    if (!resolved) {
	html_stream_close (stream);
	return;
    }

    result = gnome_vfs_open (&handle, resolved, GNOME_VFS_OPEN_READ);
    if (result != GNOME_VFS_OK) {
	d (g_warning ("Failed to open: %s", resolved));
	g_free (resolved);
	html_stream_close (stream);
	return;
    }

    g_free (resolved);

    while (gnome_vfs_read (handle, buffer, sizeof (buffer), &read_len) == GNOME_VFS_OK &&
	   read_len > 0) {
	html_stream_write (stream, buffer, (guint) read_len);
    }

    gnome_vfs_close (handle);
    html_stream_close (stream);
}

static void
html_link_clicked_cb (HtmlDocument *doc, const gchar *url, YelpHtml *html)
{
    gchar *resolved;

    g_return_if_fail (HTML_IS_DOCUMENT (doc));
    g_return_if_fail (url != NULL);
    g_return_if_fail (YELP_IS_HTML (html));

    d (g_print ("html_link_clicked_cb: %s\n", url));

    resolved = resolve_uri (html->priv->base_uri, url);
    if (!resolved)
	return;

    g_signal_emit (html, signals[URI_SELECTED], 0, resolved, FALSE);
    g_free (resolved);
}

static void
html_title_changed_cb (HtmlDocument *doc,
		       const gchar  *new_title,
		       YelpHtml     *html)
{
    g_return_if_fail (HTML_IS_DOCUMENT (doc));
    g_return_if_fail (YELP_IS_HTML (html));

    if (new_title && *new_title != '\0')
	g_signal_emit (html, signals[TITLE_CHANGED], 0, new_title);
}

static gchar *
find_link_href_at_point (HtmlView *view, gint x, gint y)
{
    HtmlBox *box;
    DomNode *node;

    if (!view->root)
	return NULL;

    box = html_event_find_root_box (view->root, x, y);
    while (box && !box->dom_node)
	box = box->parent;
    if (!box)
	return NULL;

    node = box->dom_node;
    while (node) {
	if (node->xmlnode &&
	    node->xmlnode->type == XML_ELEMENT_NODE &&
	    node->xmlnode->name &&
	    g_ascii_strcasecmp ((const gchar *) node->xmlnode->name, "a") == 0) {
	    xmlChar *href = xmlGetProp (node->xmlnode, BAD_CAST "href");
	    if (href) {
		gchar *copy = g_strdup ((const gchar *) href);
		xmlFree (href);
		return copy;
	    }
	}
	node = dom_Node__get_parentNode (node);
    }

    return NULL;
}

static gboolean
html_button_press_cb (GtkWidget *widget, GdkEventButton *event, YelpHtml *html)
{
    gchar *href;
    gchar *resolved;

    if (event->type != GDK_BUTTON_PRESS ||
	event->button != 3 ||
	event->window != GTK_LAYOUT (widget)->bin_window)
	return FALSE;

    href = find_link_href_at_point (HTML_VIEW (widget), (gint) event->x, (gint) event->y);
    if (!href)
	return FALSE;

    resolved = resolve_uri (html->priv->base_uri, href);
    g_free (href);
    if (!resolved)
	return FALSE;

    g_signal_emit (html, signals[POPUPMENU_REQUESTED], 0, resolved);
    g_free (resolved);

    return TRUE;
}

static gboolean
adjustment_timeout_cb (gpointer data)
{
    YelpHtml *html = YELP_HTML (data);
    YelpHtmlPriv *priv = html->priv;
    GtkAdjustment *adj;

    if (!priv->view) {
	priv->anchor_timeout_id = 0;
	return FALSE;
    }

    if (priv->view->relayout_timeout_id != 0 || priv->view->relayout_idle_id != 0)
	return TRUE;

    adj = gtk_layout_get_vadjustment (GTK_LAYOUT (priv->view));
    if (adj)
	gtk_adjustment_set_value (adj, adj->lower);

    adj = gtk_layout_get_hadjustment (GTK_LAYOUT (priv->view));
    if (adj)
	gtk_adjustment_set_value (adj, adj->lower);

    if (priv->anchor && *priv->anchor != '\0')
	html_view_jump_to_anchor (priv->view, priv->anchor);

    priv->anchor_timeout_id = 0;
    return FALSE;
}

static void
html_view_destroy_cb (GtkObject *object, YelpHtml *html)
{
    html_clear_find_data (html);
}

static void
yelp_html_init (YelpHtml *html)
{
    YelpHtmlPriv *priv;

    priv = g_new0 (YelpHtmlPriv, 1);
    html->priv = priv;

    priv->scrolled = gtk_scrolled_window_new (NULL, NULL);
    g_object_ref_sink (priv->scrolled);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (priv->scrolled),
				    GTK_POLICY_AUTOMATIC,
				    GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (priv->scrolled),
					 GTK_SHADOW_IN);

    priv->view = HTML_VIEW (html_view_new ());
    g_object_ref_sink (priv->view);
    priv->doc  = html_document_new ();

    html_view_set_document (priv->view, priv->doc);
    gtk_container_add (GTK_CONTAINER (priv->scrolled), GTK_WIDGET (priv->view));
    gtk_widget_set_size_request (GTK_WIDGET (priv->view), 300, 200);

    g_signal_connect (priv->doc, "link_clicked",
		      G_CALLBACK (html_link_clicked_cb), html);
    g_signal_connect (priv->doc, "request_url",
		      G_CALLBACK (html_url_requested_cb), html);
    g_signal_connect (priv->doc, "title_changed",
		      G_CALLBACK (html_title_changed_cb), html);
    g_signal_connect (priv->view, "button-press-event",
		      G_CALLBACK (html_button_press_cb), html);
    g_signal_connect (priv->view, "destroy",
		      G_CALLBACK (html_view_destroy_cb), html);

    priv->font_handler =
	yelp_settings_notify_add (YELP_SETTINGS_INFO_FONTS,
				  html_settings_style_cb,
				  html);
    priv->color_handler =
	yelp_settings_notify_add (YELP_SETTINGS_INFO_COLOR,
				  html_settings_style_cb,
				  html);
    priv->a11y_handler =
	yelp_settings_notify_add (YELP_SETTINGS_INFO_A11Y,
				  html_settings_a11y_cb,
				  html);

    html_settings_a11y_cb (html);
}

static void
yelp_html_dispose (GObject *object)
{
    YelpHtml *html = YELP_HTML (object);
    YelpHtmlPriv *priv = html->priv;

    if (priv) {
	if (priv->anchor_timeout_id) {
	    g_source_remove (priv->anchor_timeout_id);
	    priv->anchor_timeout_id = 0;
	}

	if (priv->font_handler) {
	    yelp_settings_notify_remove (YELP_SETTINGS_INFO_FONTS, priv->font_handler);
	    priv->font_handler = 0;
	}
	if (priv->color_handler) {
	    yelp_settings_notify_remove (YELP_SETTINGS_INFO_COLOR, priv->color_handler);
	    priv->color_handler = 0;
	}
	if (priv->a11y_handler) {
	    yelp_settings_notify_remove (YELP_SETTINGS_INFO_A11Y, priv->a11y_handler);
	    priv->a11y_handler = 0;
	}

	html_clear_find_data (html);

	if (priv->view) {
	    g_signal_handlers_disconnect_by_func (priv->view,
						  G_CALLBACK (html_button_press_cb),
						  html);
	    g_signal_handlers_disconnect_by_func (priv->view,
						  G_CALLBACK (html_view_destroy_cb),
						  html);
	}

	if (priv->doc) {
	    g_signal_handlers_disconnect_by_func (priv->doc,
						  G_CALLBACK (html_link_clicked_cb),
						  html);
	    g_signal_handlers_disconnect_by_func (priv->doc,
						  G_CALLBACK (html_url_requested_cb),
						  html);
	    g_signal_handlers_disconnect_by_func (priv->doc,
						  G_CALLBACK (html_title_changed_cb),
						  html);
	    priv->user_stylesheet = NULL;
	    g_object_unref (priv->doc);
	    priv->doc = NULL;
	}

	if (priv->scrolled) {
	    gtk_widget_destroy (priv->scrolled);
	    g_object_unref (priv->scrolled);
	    priv->scrolled = NULL;
	}

	if (priv->view) {
	    g_object_unref (priv->view);
	    priv->view = NULL;
	}
    }

    G_OBJECT_CLASS (yelp_html_parent_class)->dispose (object);
}

static void
yelp_html_finalize (GObject *object)
{
    YelpHtml *html = YELP_HTML (object);
    YelpHtmlPriv *priv = html->priv;

    if (priv) {
	g_free (priv->base_uri);
	g_free (priv->anchor);
	g_free (priv->find_str);
	g_free (priv);
	html->priv = NULL;
    }

    G_OBJECT_CLASS (yelp_html_parent_class)->finalize (object);
}

static void
yelp_html_class_init (YelpHtmlClass *klass)
{
    GObjectClass *object_class = G_OBJECT_CLASS (klass);

    object_class->dispose  = yelp_html_dispose;
    object_class->finalize = yelp_html_finalize;

    signals[URI_SELECTED] =
	g_signal_new ("uri_selected",
		      G_TYPE_FROM_CLASS (klass),
		      G_SIGNAL_RUN_LAST,
		      G_STRUCT_OFFSET (YelpHtmlClass, uri_selected),
		      NULL, NULL,
		      yelp_marshal_VOID__POINTER_BOOLEAN,
		      G_TYPE_NONE,
		      2, G_TYPE_POINTER, G_TYPE_BOOLEAN);

    signals[TITLE_CHANGED] =
	g_signal_new ("title_changed",
		      G_TYPE_FROM_CLASS (klass),
		      G_SIGNAL_RUN_LAST,
		      G_STRUCT_OFFSET (YelpHtmlClass, title_changed),
		      NULL, NULL,
		      yelp_marshal_VOID__STRING,
		      G_TYPE_NONE,
		      1, G_TYPE_STRING);

    signals[POPUPMENU_REQUESTED] =
	g_signal_new ("popupmenu_requested",
		      G_TYPE_FROM_CLASS (klass),
		      G_SIGNAL_RUN_LAST,
		      G_STRUCT_OFFSET (YelpHtmlClass, popupmenu_requested),
		      NULL, NULL,
		      yelp_marshal_VOID__STRING,
		      G_TYPE_NONE,
		      1, G_TYPE_STRING);
}

YelpHtml *
yelp_html_new (void)
{
    return YELP_HTML (g_object_new (YELP_TYPE_HTML, NULL));
}

void
yelp_html_set_base_uri (YelpHtml *html, const gchar *uri)
{
    YelpHtmlPriv *priv;

    g_return_if_fail (YELP_IS_HTML (html));

    priv = html->priv;
    g_free (priv->base_uri);
    priv->base_uri = g_strdup (uri);
}

void
yelp_html_open_stream (YelpHtml *html, const gchar *mime)
{
    YelpHtmlPriv *priv;
    const gchar *effective_mime;

    g_return_if_fail (YELP_IS_HTML (html));

    priv = html->priv;

    html_clear_find_data (html);

    if (priv->anchor_timeout_id) {
	g_source_remove (priv->anchor_timeout_id);
	priv->anchor_timeout_id = 0;
    }

    g_free (priv->anchor);
    priv->anchor = NULL;

    /* html_document_open_stream clears and destroys all document stylesheets. */
    priv->user_stylesheet = NULL;

    effective_mime = (mime && *mime != '\0') ? mime : "text/html";
    if (!html_document_open_stream (priv->doc, effective_mime)) {
	g_warning ("Unsupported MIME type '%s', falling back to text/html", effective_mime);
	html_document_open_stream (priv->doc, "text/html");
    }

    html_apply_user_stylesheet (html, FALSE);
}

void
yelp_html_write (YelpHtml *html, const gchar *data, gint len)
{
    g_return_if_fail (YELP_IS_HTML (html));
    g_return_if_fail (data != NULL);

    if (len == -1)
	len = (gint) strlen (data);
    if (len <= 0)
	return;

    html_document_write_stream (html->priv->doc, data, len);
}

void
yelp_html_printf (YelpHtml *html, const gchar *format, ...)
{
    va_list args;
    gchar *string;

    g_return_if_fail (YELP_IS_HTML (html));
    g_return_if_fail (format != NULL);

    va_start (args, format);
    string = g_strdup_vprintf (format, args);
    va_end (args);

    yelp_html_write (html, string, -1);
    g_free (string);
}

void
yelp_html_close (YelpHtml *html)
{
    YelpHtmlPriv *priv;

    g_return_if_fail (YELP_IS_HTML (html));

    priv = html->priv;
    html_document_close_stream (priv->doc);

    if (priv->anchor_timeout_id)
	g_source_remove (priv->anchor_timeout_id);
    priv->anchor_timeout_id = g_timeout_add (ADJUSTMENT_TIMEOUT_INTERVAL,
					     adjustment_timeout_cb,
					     html);
}

GtkWidget *
yelp_html_get_widget (YelpHtml *html)
{
    g_return_val_if_fail (YELP_IS_HTML (html), NULL);

    return html->priv->scrolled;
}

void
yelp_html_jump_to_anchor (YelpHtml *html, const gchar *anchor)
{
    YelpHtmlPriv *priv;

    g_return_if_fail (YELP_IS_HTML (html));

    priv = html->priv;

    g_free (priv->anchor);
    priv->anchor = g_strdup (anchor);

    if (priv->anchor && *priv->anchor != '\0' &&
	priv->doc && priv->doc->state == HTML_DOCUMENT_STATE_DONE &&
	priv->view && priv->view->relayout_timeout_id == 0 &&
	priv->view->relayout_idle_id == 0) {
	html_view_jump_to_anchor (priv->view, priv->anchor);
    }
}

void
yelp_html_copy_selection (YelpHtml *html)
{
    gchar *text;

    g_return_if_fail (YELP_IS_HTML (html));

    if (!html->priv->view)
	return;

    text = html_selection_get_text (html->priv->view);
    if (text) {
	GtkClipboard *clipboard = gtk_clipboard_get (GDK_SELECTION_CLIPBOARD);
	gtk_clipboard_set_text (clipboard, text, -1);
	g_free (text);
    }
}

static void
collect_text_boxes (HtmlBox *box, GList **list)
{
    if (!box)
	return;

    if (HTML_IS_BOX_TEXT (box)) {
	gint len = 0;
	gchar *text = html_box_text_get_text (HTML_BOX_TEXT (box), &len);
	if (text && len > 0) {
	    YelpHtmlFindBox *entry = g_new (YelpHtmlFindBox, 1);
	    entry->box = box;
	    entry->char_len = (gint) g_utf8_strlen (text, len);
	    if (entry->char_len > 0)
		*list = g_list_prepend (*list, entry);
	    else
		g_free (entry);
	}
    }

    for (HtmlBox *child = box->children; child != NULL; child = child->next)
	collect_text_boxes (child, list);
}

void
yelp_html_select_all (YelpHtml *html)
{
    YelpHtmlPriv *priv;
    GList *boxes = NULL;
    GList *l;
    HtmlBox *first_box = NULL;
    gint total_chars = 0;

    g_return_if_fail (YELP_IS_HTML (html));

    priv = html->priv;
    if (!priv->view || !priv->view->root)
	return;

    collect_text_boxes (priv->view->root, &boxes);
    boxes = g_list_reverse (boxes);

    for (l = boxes; l != NULL; l = l->next) {
	YelpHtmlFindBox *entry = l->data;
	if (!first_box)
	    first_box = entry->box;
	total_chars += entry->char_len;
	g_free (entry);
    }
    g_list_free (boxes);

    if (first_box && total_chars > 0)
	html_selection_extend (priv->view, first_box, 0, total_chars);
}

static void
html_clear_find_data (YelpHtml *html)
{
    YelpHtmlPriv *priv = html->priv;

    if (priv->find_list) {
	if (priv->view && priv->view->root)
	    html_selection_clear (priv->view);
	g_list_free_full (priv->find_list, g_free);
	priv->find_list = NULL;
    }

    priv->find_elem = NULL;
    priv->find_match_start = 0;
    priv->find_match_end = 0;
    priv->find_has_match = FALSE;
    g_free (priv->find_str);
    priv->find_str = NULL;
}

static gboolean
utf8_match_here (const gchar *hay,
		 const gchar *hay_end,
		 const gchar *needle,
		 gboolean     match_case,
		 gint        *matched_chars)
{
    const gchar *hp = hay;
    const gchar *np = needle;
    gint chars = 0;

    while (*np != '\0') {
	if (hp >= hay_end)
	    return FALSE;

	gunichar hc = g_utf8_get_char (hp);
	gunichar nc = g_utf8_get_char (np);

	if (!match_case) {
	    hc = g_unichar_tolower (hc);
	    nc = g_unichar_tolower (nc);
	}

	if (hc != nc)
	    return FALSE;

	hp = g_utf8_next_char (hp);
	np = g_utf8_next_char (np);
	chars++;
    }

    *matched_chars = chars;
    return TRUE;
}

static gboolean
find_in_box (YelpHtmlFindBox *entry,
	     const gchar     *needle,
	     gboolean         match_case,
	     gboolean         forward,
	     gint             limit_char,
	     gint            *out_start,
	     gint            *out_len)
{
    gint len = 0;
    gchar *text = html_box_text_get_text (HTML_BOX_TEXT (entry->box), &len);
    const gchar *end;
    const gchar *p;
    gint char_idx;
    gboolean found = FALSE;
    gint best_start = 0;
    gint best_len = 0;

    if (!text || len <= 0)
	return FALSE;

    end = text + len;

    for (p = text, char_idx = 0; p < end; p = g_utf8_next_char (p), char_idx++) {
	gint mlen = 0;

	if (forward && char_idx < limit_char)
	    continue;
	if (!forward && char_idx >= limit_char)
	    break;

	if (utf8_match_here (p, end, needle, match_case, &mlen)) {
	    if (forward) {
		*out_start = char_idx;
		*out_len = mlen;
		return TRUE;
	    }
	    if (char_idx + mlen <= limit_char) {
		best_start = char_idx;
		best_len = mlen;
		found = TRUE;
	    }
	}
    }

    if (found) {
	*out_start = best_start;
	*out_len = best_len;
    }

    return found;
}

gboolean
yelp_html_find (YelpHtml    *html,
		const gchar *find_string,
		gboolean     match_case,
		gboolean     wrap,
		gboolean     forward)
{
    YelpHtmlPriv *priv;
    GList *start_elem;
    GList *cur;
    gint first_limit;
    gboolean wrapped = FALSE;

    g_return_val_if_fail (YELP_IS_HTML (html), FALSE);

    priv = html->priv;
    if (!find_string || *find_string == '\0' || !priv->view || !priv->view->root) {
	if (priv->view)
	    html_selection_clear (priv->view);
	return FALSE;
    }

    if (!priv->find_list) {
	collect_text_boxes (priv->view->root, &priv->find_list);
	priv->find_list = g_list_reverse (priv->find_list);
	if (!priv->find_list)
	    return FALSE;
    }

    if (!priv->find_str || strcmp (priv->find_str, find_string) != 0) {
	g_free (priv->find_str);
	priv->find_str = g_strdup (find_string);
	priv->find_has_match = FALSE;
	priv->find_elem = forward ? priv->find_list : g_list_last (priv->find_list);
    }

    if (priv->find_has_match && priv->find_elem) {
	start_elem = priv->find_elem;
	first_limit = forward ? priv->find_match_end : priv->find_match_start;
    } else {
	start_elem = forward ? priv->find_list : g_list_last (priv->find_list);
	first_limit = forward ? 0 : ((YelpHtmlFindBox *) start_elem->data)->char_len;
    }

    cur = start_elem;
    while (cur) {
	YelpHtmlFindBox *entry = cur->data;
	gint limit;
	gint mstart = 0;
	gint mlen = 0;

	if (cur == start_elem && !wrapped)
	    limit = first_limit;
	else
	    limit = forward ? 0 : entry->char_len;

	if (find_in_box (entry, find_string, match_case, forward, limit, &mstart, &mlen)) {
	    priv->find_elem = cur;
	    priv->find_match_start = mstart;
	    priv->find_match_end = mstart + mlen;
	    priv->find_has_match = TRUE;

	    html_selection_extend (priv->view, entry->box, mstart, mlen);
	    if (entry->box->dom_node)
		html_view_scroll_to_node (priv->view,
					  entry->box->dom_node,
					  HTML_VIEW_SCROLL_TO_TOP);
	    return TRUE;
	}

	if (wrapped && cur == start_elem)
	    break;

	cur = forward ? cur->next : cur->prev;
	if (!cur) {
	    if (!wrap || wrapped)
		break;
	    wrapped = TRUE;
	    cur = forward ? priv->find_list : g_list_last (priv->find_list);
	}
    }

    return FALSE;
}
