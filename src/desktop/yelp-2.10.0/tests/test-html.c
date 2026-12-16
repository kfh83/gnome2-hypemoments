#include <config.h>

#include <gconf/gconf-client.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <gtkmozembed.h>
#include <libgnomevfs/gnome-vfs.h>
#include <string.h>

#include "yelp-gecko-utils.h"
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
test_xhtml_and_title (void)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	GtkWidget *embed = yelp_html_get_widget (html);
	g_autofree gchar *title = NULL;
	const gchar *xhtml =
		"<html xmlns=\"http://www.w3.org/1999/xhtml\">"
		"<head><title>XHTML Demo</title></head>"
		"<body>"
		"<div class=\"empty\"/>"
		"<a name=\"mid\"/>"
		"<p id=\"greeting\">Hello World</p>"
		"</body></html>";

	g_assert_true (GTK_IS_MOZ_EMBED (embed));

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), embed);
	gtk_widget_show_all (win);

	g_signal_connect (html, "title_changed", G_CALLBACK (title_cb), &title);

	yelp_html_set_base_uri (html, "file:///tmp/demo.xhtml");
	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html, xhtml, -1);
	yelp_html_close (html);
	pump_events (200);

	g_assert_cmpstr (title, ==, "XHTML Demo");

	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
test_uri_selected (void)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	GtkWidget *embed = yelp_html_get_widget (html);
	GPtrArray *uris = g_ptr_array_new_with_free_func (g_free);
	gboolean ret = FALSE;

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), embed);
	gtk_widget_show_all (win);

	g_signal_connect (html, "uri_selected", G_CALLBACK (uri_selected_cb), uris);

	g_signal_emit_by_name (embed, "open_uri", "x-yelp-toc:Desktop", &ret);
	g_assert_true (ret);
	g_signal_emit_by_name (embed, "open_uri", "man:ls(1)", &ret);
	g_assert_true (ret);

	g_assert_cmpuint (uris->len, ==, 2);
	g_assert_cmpstr (g_ptr_array_index (uris, 0), ==, "x-yelp-toc:Desktop");
	g_assert_cmpstr (g_ptr_array_index (uris, 1), ==, "man:ls(1)");

	g_ptr_array_free (uris, TRUE);
	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
test_fonts_caret_and_unset_gconf (void)
{
	GConfClient *client = gconf_client_get_default ();
	GConfValue *def_caret;
	GConfValue *def_sysfonts;
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	gint size_large, size_small;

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
	pump_events (100);

	/* Caret browsing driven by GConf into Gecko preferences. */
	gconf_client_set_bool (client, "/apps/yelp/use_caret", TRUE, NULL);
	pump_events (100);
	g_assert_true (yelp_gecko_get_caret ());

	gconf_client_set_bool (client, "/apps/yelp/use_caret", FALSE, NULL);
	pump_events (100);
	g_assert_false (yelp_gecko_get_caret ());

	/* Font size changes driven by GConf into Gecko preferences. */
	gconf_client_set_bool (client, "/apps/yelp/use_system_fonts", FALSE, NULL);
	gconf_client_set_string (client, "/apps/yelp/variable_font", "Serif 22", NULL);
	pump_events (100);
	size_large = yelp_gecko_get_font_size (YELP_FONT_VARIABLE);

	gconf_client_set_string (client, "/apps/yelp/variable_font", "Sans 9", NULL);
	pump_events (100);
	size_small = yelp_gecko_get_font_size (YELP_FONT_VARIABLE);
	g_assert_cmpint (size_large, ==, 22);
	g_assert_cmpint (size_small, ==, 9);

	/* Unsetting GConf keys (including one with no schema default, so entry->value == NULL)
	 * must not crash yelp-settings or Gecko preference callbacks. */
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
	GtkWidget *embed = yelp_html_get_widget (html);
	GString *doc = g_string_new (
		"<html xmlns=\"http://www.w3.org/1999/xhtml\"><body>"
		"<a name=\"top\"/>"
		"<p>Alpha caf\xc3\xa9 ALPHA beta</p>");
	g_autofree gchar *clip = NULL;
	gint mid_y, bot_y;

	for (int i = 0; i < 35; i++)
		g_string_append_printf (doc, "<p>Filler line number %d for scroll height.</p>", i);
	g_string_append (doc, "<a name=\"mid\"/><p>Middle caf\xc3\xa9 marker</p>");
	for (int i = 0; i < 35; i++)
		g_string_append_printf (doc, "<p>Lower filler line number %d.</p>", i);
	g_string_append (doc, "<h2 id=\"bottom\">Bottom Target</h2></body></html>");

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 220);
	gtk_container_add (GTK_CONTAINER (win), embed);
	gtk_widget_show_all (win);
	gtk_widget_grab_focus (embed);

	yelp_html_set_base_uri (html, "file:///tmp/select.xhtml");
	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html, doc->str, (gint) doc->len);
	yelp_html_close (html);
	pump_events (200);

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

	/* Select all + copy selection. */
	yelp_html_select_all (html);
	yelp_html_copy_selection (html);
	pump_events (50);
	clip = gtk_clipboard_wait_for_text (gtk_clipboard_get (GDK_SELECTION_CLIPBOARD));
	g_assert_nonnull (clip);
	g_assert_nonnull (strstr (clip, "Alpha"));
	g_assert_nonnull (strstr (clip, "Bottom Target"));

	/* Anchor jump: named <a name="mid"/> and element <h2 id="bottom">. */
	yelp_html_jump_to_anchor (html, "top");
	pump_events (100);
	yelp_html_jump_to_anchor (html, "mid");
	pump_events (100);
	mid_y = yelp_gecko_get_scroll_y (GTK_MOZ_EMBED (embed));
	g_assert_cmpint (mid_y, >, 0);

	yelp_html_jump_to_anchor (html, "bottom");
	pump_events (100);
	bot_y = yelp_gecko_get_scroll_y (GTK_MOZ_EMBED (embed));
	g_assert_cmpint (bot_y, >, mid_y);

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
	const gchar *moz_home;
	g_autofree gchar *profile_dir = NULL;
	int rc;

	g_test_init (&argc, &argv, NULL);
	gtk_init (&argc, &argv);
	g_assert_true (gnome_vfs_init ());
	load_schemas ();
	yelp_settings_init ();

	temp_dir = g_dir_make_tmp ("yelp-html-test-XXXXXX", &error);
	g_assert_no_error (error);

	moz_home = g_getenv ("MOZILLA_FIVE_HOME");
	gtk_moz_embed_set_comp_path ((char *) (moz_home ? moz_home : MOZILLA_HOME));
	profile_dir = g_build_filename (temp_dir, "mozilla-profile", NULL);
	g_assert_cmpint (g_mkdir_with_parents (profile_dir, 0700), ==, 0);
	gtk_moz_embed_set_profile_path (profile_dir, "yelp-test");

	g_test_add_func ("/yelp/html/xhtml-and-title", test_xhtml_and_title);
	g_test_add_func ("/yelp/html/uri-selected", test_uri_selected);
	g_test_add_func ("/yelp/html/fonts-caret-gconf", test_fonts_caret_and_unset_gconf);
	g_test_add_func ("/yelp/html/select-copy-find-anchor", test_select_copy_find_and_anchor);

	rc = g_test_run ();

	rm_rf (temp_dir);
	g_free (temp_dir);
	gnome_vfs_shutdown ();

	return rc;
}
