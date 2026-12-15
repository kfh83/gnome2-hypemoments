#include <config.h>

#include <gconf/gconf-client.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <libgnomevfs/gnome-vfs.h>
#include <libgtkhtml/gtkhtml.h>
#include <libgtkhtml/layout/htmlbox.h>
#include <libgtkhtml/layout/htmlboxtext.h>
#include <libgtkhtml/layout/htmlstyle.h>
#include <libgtkhtml/view/htmlview.h>
#include <string.h>

#include "yelp-html.h"
#include "yelp-settings.h"

static gchar *temp_dir = NULL;

static void
load_schemas (void)
{
	const gchar *schemas = g_getenv ("TEST_SCHEMAS");
	const gchar *gconftool = g_getenv ("TEST_GCONFTOOL");
	g_autofree gchar *opt = NULL;
	gchar *argv[3];
	gint status = -1;

	g_assert_nonnull (schemas);
	g_assert_nonnull (gconftool);

	opt = g_strconcat ("--install-schema-file=", schemas, NULL);
	argv[0] = (gchar *) gconftool;
	argv[1] = opt;
	argv[2] = NULL;

	g_assert_true (g_spawn_sync (NULL, argv, NULL,
				     G_SPAWN_STDOUT_TO_DEV_NULL,
				     NULL, NULL, NULL, NULL,
				     &status, NULL));
	g_assert_cmpint (status, ==, 0);
}

static void
pump_events (guint ms)
{
	gint64 end = g_get_monotonic_time () + (gint64) ms * 1000;

	while (g_get_monotonic_time () < end) {
		while (g_main_context_iteration (NULL, FALSE))
			;
		g_usleep (2000);
	}
}

static HtmlView *
get_html_view (YelpHtml *html)
{
	GtkWidget *sw = yelp_html_get_widget (html);
	GtkWidget *child = gtk_bin_get_child (GTK_BIN (sw));
	g_assert_true (HTML_IS_VIEW (child));
	return HTML_VIEW (child);
}

static void
collect_boxes_by_tag (HtmlBox *box, const gchar *tag, GPtrArray *out)
{
	if (!box)
		return;
	if (box->dom_node && box->dom_node->xmlnode &&
	    box->dom_node->xmlnode->type == XML_ELEMENT_NODE &&
	    box->dom_node->xmlnode->name &&
	    g_ascii_strcasecmp ((const gchar *) box->dom_node->xmlnode->name, tag) == 0) {
		g_ptr_array_add (out, box);
	}
	for (HtmlBox *child = box->children; child != NULL; child = child->next)
		collect_boxes_by_tag (child, tag, out);
}

static HtmlBox *
find_box_by_id (HtmlBox *box, const gchar *id)
{
	if (!box)
		return NULL;
	if (box->dom_node && box->dom_node->xmlnode &&
	    box->dom_node->xmlnode->type == XML_ELEMENT_NODE) {
		xmlChar *prop = xmlGetProp (box->dom_node->xmlnode, BAD_CAST "id");
		if (prop) {
			gboolean match = (strcmp ((const char *) prop, id) == 0);
			xmlFree (prop);
			if (match)
				return box;
		}
	}
	for (HtmlBox *child = box->children; child != NULL; child = child->next) {
		HtmlBox *found = find_box_by_id (child, id);
		if (found)
			return found;
	}
	return NULL;
}

static void
title_cb (YelpHtml *html, const gchar *title, gpointer data)
{
	gchar **out = data;
	g_free (*out);
	*out = g_strdup (title);
}

static void
uri_selected_cb (YelpHtml *html, gchar *uri, gboolean handled, gpointer data)
{
	GPtrArray *list = data;
	g_assert_false (handled);
	g_ptr_array_add (list, g_strdup (uri));
}

static void
popup_cb (YelpHtml *html, const gchar *uri, gpointer data)
{
	gchar **out = data;
	g_free (*out);
	*out = g_strdup (uri);
}

static void
test_xhtml_and_title (void)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	HtmlView *view = get_html_view (html);
	g_autofree gchar *title = NULL;
	const gchar *xhtml =
		"<html xmlns=\"http://www.w3.org/1999/xhtml\">"
		"<head><title>XHTML Demo</title></head>"
		"<body>"
		"<div class=\"empty\"/>"
		"<a name=\"mid\"/>"
		"<p id=\"greeting\">Hello World</p>"
		"</body></html>";

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), yelp_html_get_widget (html));
	gtk_widget_show_all (win);

	g_signal_connect (html, "title_changed", G_CALLBACK (title_cb), &title);

	yelp_html_set_base_uri (html, "file:///tmp/demo.xhtml");
	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html, xhtml, -1);
	yelp_html_close (html);
	pump_events (100);

	g_assert_cmpstr (title, ==, "XHTML Demo");
	g_assert_nonnull (view->root);
	g_assert_nonnull (find_box_by_id (view->root, "greeting"));

	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
test_images_request_url (void)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	HtmlView *view = get_html_view (html);
	g_autofree gchar *png_path = g_build_filename (temp_dir, "dot.png", NULL);
	g_autofree gchar *base_uri = g_strconcat ("file://", temp_dir, "/index.html", NULL);
	g_autofree gchar *xhtml = NULL;
	GdkPixbuf *pb;
	GError *error = NULL;
	GPtrArray *imgs;

	pb = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 37, 29);
	gdk_pixbuf_fill (pb, 0x336699ff);
	g_assert_true (gdk_pixbuf_save (pb, png_path, "png", &error, NULL));
	g_assert_no_error (error);
	g_object_unref (pb);

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), yelp_html_get_widget (html));
	gtk_widget_show_all (win);

	xhtml = g_strdup_printf (
		"<html xmlns=\"http://www.w3.org/1999/xhtml\">"
		"<body>"
		"<p><img src=\"dot.png\" alt=\"rel\"/><img src=\"%s\" alt=\"abs\"/></p>"
		"</body></html>",
		png_path);

	yelp_html_set_base_uri (html, base_uri);
	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html, xhtml, -1);
	yelp_html_close (html);
	pump_events (150);

	imgs = g_ptr_array_new ();
	collect_boxes_by_tag (view->root, "img", imgs);
	g_assert_cmpuint (imgs->len, ==, 2);
	for (guint i = 0; i < imgs->len; i++) {
		HtmlBox *box = g_ptr_array_index (imgs, i);
		g_assert_cmpint (box->width, ==, 37);
		g_assert_cmpint (box->height, ==, 29);
	}
	g_ptr_array_free (imgs, TRUE);

	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
test_links_and_popup (void)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	HtmlView *view = get_html_view (html);
	g_autofree gchar *base_uri = g_strconcat ("file://", temp_dir, "/index.html", NULL);
	g_autofree gchar *expected_rel = g_strconcat ("file://", temp_dir, "/other.html", NULL);
	g_autofree gchar *expected_frag = g_strconcat ("file://", temp_dir, "/index.html#sec2", NULL);
	GPtrArray *uris = g_ptr_array_new_with_free_func (g_free);
	g_autofree gchar *popup_uri = NULL;
	HtmlBox *link_box;
	HtmlBox *plain_box;
	GdkEventButton ev;
	gboolean handled = FALSE;

	const gchar *xhtml =
		"<html xmlns=\"http://www.w3.org/1999/xhtml\">"
		"<body>"
		"<p><a id=\"rel\" href=\"other.html\">Other Page</a></p>"
		"<p id=\"plain\">Plain paragraph</p>"
		"</body></html>";

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), yelp_html_get_widget (html));
	gtk_widget_show_all (win);

	g_signal_connect (html, "uri_selected", G_CALLBACK (uri_selected_cb), uris);
	g_signal_connect (html, "popupmenu_requested", G_CALLBACK (popup_cb), &popup_uri);

	yelp_html_set_base_uri (html, base_uri);
	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html, xhtml, -1);
	yelp_html_close (html);
	pump_events (150);

	/* Emit link_clicked on the underlying HtmlDocument to test URI resolution. */
	g_signal_emit_by_name (view->document, "link_clicked", "other.html");
	g_signal_emit_by_name (view->document, "link_clicked", "#sec2");
	g_signal_emit_by_name (view->document, "link_clicked", "x-yelp-toc:Desktop");
	g_signal_emit_by_name (view->document, "link_clicked", "man:ls(1)");
	g_signal_emit_by_name (view->document, "link_clicked", "http://example.org/");

	g_assert_cmpuint (uris->len, ==, 5);
	g_assert_cmpstr (g_ptr_array_index (uris, 0), ==, expected_rel);
	g_assert_cmpstr (g_ptr_array_index (uris, 1), ==, expected_frag);
	g_assert_cmpstr (g_ptr_array_index (uris, 2), ==, "x-yelp-toc:Desktop");
	g_assert_cmpstr (g_ptr_array_index (uris, 3), ==, "man:ls(1)");
	g_assert_cmpstr (g_ptr_array_index (uris, 4), ==, "http://example.org/");

	/* Right-click on the link box must emit popupmenu_requested. */
	link_box = find_box_by_id (view->root, "rel");
	g_assert_nonnull (link_box);
	if (link_box->children)
		link_box = link_box->children;
	memset (&ev, 0, sizeof (ev));
	ev.type = GDK_BUTTON_PRESS;
	ev.window = GTK_LAYOUT (view)->bin_window;
	ev.button = 3;
	ev.x = html_box_get_absolute_x (link_box) + MAX (1, link_box->width / 2);
	ev.y = html_box_get_absolute_y (link_box) + MAX (1, link_box->height / 2);
	handled = gtk_widget_event (GTK_WIDGET (view), (GdkEvent *) &ev);
	g_assert_true (handled);
	g_assert_cmpstr (popup_uri, ==, expected_rel);

	/* Right-click on non-link paragraph must not emit popupmenu_requested. */
	g_clear_pointer (&popup_uri, g_free);
	plain_box = find_box_by_id (view->root, "plain");
	g_assert_nonnull (plain_box);
	if (plain_box->children)
		plain_box = plain_box->children;
	ev.x = html_box_get_absolute_x (plain_box) + MAX (1, plain_box->width / 2);
	ev.y = html_box_get_absolute_y (plain_box) + MAX (1, plain_box->height / 2);
	gtk_widget_event (GTK_WIDGET (view), (GdkEvent *) &ev);
	g_assert_null (popup_uri);

	g_ptr_array_free (uris, TRUE);
	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
test_fonts_restyle_caret_and_unset_gconf (void)
{
	GConfClient *client = gconf_client_get_default ();
	GConfValue *def_caret;
	GConfValue *def_sysfonts;
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	HtmlView *view = get_html_view (html);
	HtmlBox *para;
	gfloat size_large, size_small;
	gboolean caret = TRUE;

	/* Verify fixed yelp.schemas: use_caret applies to /apps/yelp/use_caret (default false)
	 * and /apps/yelp/use_system_fonts keeps default true. */
	def_caret = gconf_client_get_default_from_schema (client, "/apps/yelp/use_caret", NULL);
	g_assert_nonnull (def_caret);
	g_assert_cmpint (def_caret->type, ==, GCONF_VALUE_BOOL);
	g_assert_false (gconf_value_get_bool (def_caret));
	gconf_value_free (def_caret);

	def_sysfonts = gconf_client_get_default_from_schema (client, "/apps/yelp/use_system_fonts", NULL);
	g_assert_nonnull (def_sysfonts);
	g_assert_cmpint (def_sysfonts->type, ==, GCONF_VALUE_BOOL);
	g_assert_true (gconf_value_get_bool (def_sysfonts));
	gconf_value_free (def_sysfonts);

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), yelp_html_get_widget (html));
	gtk_widget_show_all (win);

	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html,
			 "<html xmlns=\"http://www.w3.org/1999/xhtml\">"
			 "<body><p id=\"p1\">Styled text</p></body></html>",
			 -1);
	yelp_html_close (html);
	pump_events (100);

	/* Caret browsing driven by GConf. */
	g_object_get (view, "caret-enabled", &caret, NULL);
	g_assert_false (caret);

	gconf_client_set_bool (client, "/apps/yelp/use_caret", TRUE, NULL);
	pump_events (100);
	g_object_get (view, "caret-enabled", &caret, NULL);
	g_assert_true (caret);

	gconf_client_set_bool (client, "/apps/yelp/use_caret", FALSE, NULL);
	pump_events (100);
	g_object_get (view, "caret-enabled", &caret, NULL);
	g_assert_false (caret);

	/* Live font restyle via synthesized user stylesheet. */
	gconf_client_set_bool (client, "/apps/yelp/use_system_fonts", FALSE, NULL);
	gconf_client_set_string (client, "/apps/yelp/variable_font", "Serif 22", NULL);
	pump_events (100);

	para = find_box_by_id (view->root, "p1");
	g_assert_nonnull (para);
	g_assert_nonnull (HTML_BOX_GET_STYLE (para));
	size_large = HTML_BOX_GET_STYLE (para)->inherited->font_spec->size;

	gconf_client_set_string (client, "/apps/yelp/variable_font", "Sans 9", NULL);
	pump_events (100);

	para = find_box_by_id (view->root, "p1");
	g_assert_nonnull (para);
	g_assert_nonnull (HTML_BOX_GET_STYLE (para));
	size_small = HTML_BOX_GET_STYLE (para)->inherited->font_spec->size;
	g_assert_cmpfloat (size_large, >, size_small);

	/* Unsetting GConf keys (including one with no schema default, so entry->value == NULL)
	 * must not crash yelp-settings callbacks. */
	gconf_client_set_string (client, "/desktop/gnome/interface/font_name", "Sans 11", NULL);
	pump_events (50);
	gconf_client_unset (client, "/desktop/gnome/interface/font_name", NULL);
	gconf_client_unset (client, "/apps/yelp/use_caret", NULL);
	gconf_client_unset (client, "/apps/yelp/use_system_fonts", NULL);
	gconf_client_unset (client, "/apps/yelp/variable_font", NULL);
	pump_events (100);

	g_object_unref (client);
	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
test_select_copy_find_and_anchor (void)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	GtkScrolledWindow *sw = GTK_SCROLLED_WINDOW (yelp_html_get_widget (html));
	GtkAdjustment *vadj = gtk_scrolled_window_get_vadjustment (sw);
	GString *doc = g_string_new (
		"<html xmlns=\"http://www.w3.org/1999/xhtml\"><body>"
		"<a name=\"top\"/>"
		"<p>Alpha caf\xc3\xa9 ALPHA beta</p>");
	g_autofree gchar *clip = NULL;
	gdouble mid_y, bot_y;

	for (int i = 0; i < 35; i++)
		g_string_append_printf (doc, "<p>Filler line number %d for scroll height.</p>", i);
	g_string_append (doc, "<a name=\"mid\"/><p>Middle caf\xc3\xa9 marker</p>");
	for (int i = 0; i < 35; i++)
		g_string_append_printf (doc, "<p>Lower filler line number %d.</p>", i);
	g_string_append (doc, "<h2 id=\"bottom\">Bottom Target</h2></body></html>");

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 220);
	gtk_container_add (GTK_CONTAINER (win), GTK_WIDGET (sw));
	gtk_widget_show_all (win);

	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html, doc->str, (gint) doc->len);
	yelp_html_close (html);
	pump_events (200);

	/* Select all + copy selection. */
	yelp_html_select_all (html);
	yelp_html_copy_selection (html);
	clip = gtk_clipboard_wait_for_text (gtk_clipboard_get (GDK_SELECTION_CLIPBOARD));
	g_assert_nonnull (clip);
	g_assert_nonnull (strstr (clip, "Alpha"));
	g_assert_nonnull (strstr (clip, "Bottom Target"));

	/* Find: case-insensitive forward, end, backward reversal. */
	g_assert_true (yelp_html_find (html, "alpha", FALSE, FALSE, TRUE));
	g_assert_true (yelp_html_find (html, "alpha", FALSE, FALSE, TRUE));
	g_assert_false (yelp_html_find (html, "alpha", FALSE, FALSE, TRUE));
	g_assert_true (yelp_html_find (html, "alpha", FALSE, FALSE, FALSE));
	g_assert_false (yelp_html_find (html, "alpha", FALSE, FALSE, FALSE));

	/* Find: case-sensitive matches only exact case. */
	g_assert_true (yelp_html_find (html, "ALPHA", TRUE, FALSE, TRUE));
	g_assert_false (yelp_html_find (html, "ALPHA", TRUE, FALSE, TRUE));

	/* Find: UTF-8 case-insensitive + wrap. */
	g_assert_true (yelp_html_find (html, "CAF\xc3\x89", FALSE, TRUE, TRUE));
	g_assert_true (yelp_html_find (html, "CAF\xc3\x89", FALSE, TRUE, TRUE));
	g_assert_true (yelp_html_find (html, "CAF\xc3\x89", FALSE, TRUE, TRUE));

	/* Find: missing string. */
	g_assert_false (yelp_html_find (html, "not-in-doc-xyz", FALSE, TRUE, TRUE));

	/* Anchor jump: named <a name="mid"/> and element <h2 id="bottom">. */
	gtk_adjustment_set_value (vadj, 0.0);
	pump_events (50);
	yelp_html_jump_to_anchor (html, "mid");
	pump_events (150);
	mid_y = gtk_adjustment_get_value (vadj);
	g_assert_cmpfloat (mid_y, >, 0.0);

	yelp_html_jump_to_anchor (html, "bottom");
	pump_events (150);
	bot_y = gtk_adjustment_get_value (vadj);
	g_assert_cmpfloat (bot_y, >, mid_y);

	g_string_free (doc, TRUE);
	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
rm_rf (const gchar *path)
{
	if (g_file_test (path, G_FILE_TEST_IS_DIR)) {
		GDir *dir = g_dir_open (path, 0, NULL);
		if (dir) {
			const gchar *name;
			while ((name = g_dir_read_name (dir)) != NULL) {
				g_autofree gchar *child = g_build_filename (path, name, NULL);
				rm_rf (child);
			}
			g_dir_close (dir);
		}
		g_rmdir (path);
	} else {
		g_unlink (path);
	}
}

int
main (int argc, char **argv)
{
	g_autoptr (GError) error = NULL;
	int rc;

	g_test_init (&argc, &argv, NULL);
	gtk_init (&argc, &argv);
	g_assert_true (gnome_vfs_init ());
	load_schemas ();
	yelp_settings_init ();

	temp_dir = g_dir_make_tmp ("yelp-html-test-XXXXXX", &error);
	g_assert_no_error (error);

	g_test_add_func ("/yelp/html/xhtml-and-title", test_xhtml_and_title);
	g_test_add_func ("/yelp/html/images-request-url", test_images_request_url);
	g_test_add_func ("/yelp/html/links-and-popup", test_links_and_popup);
	g_test_add_func ("/yelp/html/fonts-restyle-caret-gconf", test_fonts_restyle_caret_and_unset_gconf);
	g_test_add_func ("/yelp/html/select-copy-find-anchor", test_select_copy_find_and_anchor);

	rc = g_test_run ();

	rm_rf (temp_dir);
	g_free (temp_dir);
	gnome_vfs_shutdown ();

	return rc;
}
