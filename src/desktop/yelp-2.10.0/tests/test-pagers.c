#include <config.h>

#include <bzlib.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <gtkmozembed.h>
#include <libgnomevfs/gnome-vfs.h>
#include <string.h>

#include "yelp-db-pager.h"
#include "yelp-html.h"
#ifdef ENABLE_INFO
#include "yelp-info-pager.h"
#endif
#ifdef ENABLE_MAN
#include "yelp-man-pager.h"
#endif
#include "yelp-pager.h"
#include "yelp-settings.h"
#include "yelp-toc-pager.h"
#include "yelp-utils.h"

gboolean main_running = TRUE;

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

typedef struct {
	gint finish_count;
	gint error_count;
	gint page_count;
	gboolean had_man_on_finish;
	YelpPager *pager;
} PagerWatch;

static void
on_pager_finish (YelpPager *pager, gpointer data)
{
	PagerWatch *w = data;
	w->finish_count++;
	if (yelp_pager_get_page (pager, "Man") != NULL)
		w->had_man_on_finish = TRUE;
}

static void
on_pager_error (YelpPager *pager, gpointer data)
{
	PagerWatch *w = data;
	w->error_count++;
}

static void
on_pager_page (YelpPager *pager, const gchar *page_id, gpointer data)
{
	PagerWatch *w = data;
	w->page_count++;
}

static void
run_pager_until_done (YelpPager *pager, PagerWatch *watch)
{
	gint64 deadline = g_get_monotonic_time () + 15 * G_USEC_PER_SEC;

	g_signal_connect (pager, "finish", G_CALLBACK (on_pager_finish), watch);
	g_signal_connect (pager, "error", G_CALLBACK (on_pager_error), watch);
	g_signal_connect (pager, "page", G_CALLBACK (on_pager_page), watch);

	g_assert_true (yelp_pager_start (pager));

	while (yelp_pager_get_state (pager) < YELP_PAGER_STATE_ERROR &&
	       g_get_monotonic_time () < deadline) {
		while (g_main_context_iteration (NULL, FALSE))
			;
		g_usleep (2000);
	}
	/* Drain any trailing idles briefly. */
	for (int i = 0; i < 10; i++) {
		while (g_main_context_iteration (NULL, FALSE))
			;
		g_usleep (2000);
	}
}

static void
render_page_in_html (const YelpPage *page)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	YelpHtml *html = yelp_html_new ();
	GtkWidget *embed = yelp_html_get_widget (html);

	g_assert_true (GTK_IS_MOZ_EMBED (embed));

	gtk_window_set_default_size (GTK_WINDOW (win), 400, 300);
	gtk_container_add (GTK_CONTAINER (win), embed);
	gtk_widget_show_all (win);

	yelp_html_open_stream (html, "application/xhtml+xml");
	yelp_html_write (html, page->contents, -1);
	yelp_html_close (html);

	for (int i = 0; i < 50; i++) {
		while (g_main_context_iteration (NULL, FALSE))
			;
		g_usleep (2000);
	}

	gtk_widget_destroy (win);
	g_object_unref (html);
}

static void
test_db_pager_and_null_frag (void)
{
	g_autofree gchar *xml_path = g_build_filename (temp_dir, "article.xml", NULL);
	g_autofree gchar *uri = g_strconcat ("file://", xml_path, NULL);
	const gchar *docbook =
		"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
		"<article id=\"index\">\n"
		"  <articleinfo><title>Sample Guide</title></articleinfo>\n"
		"  <sect1 id=\"intro\">\n"
		"    <title>Introduction</title>\n"
		"    <para>See <xref linkend=\"details\"/> for more.</para>\n"
		"    <note><para>Remember this note.</para></note>\n"
		"    <sect2 id=\"details\">\n"
		"      <title>Details</title>\n"
		"      <programlisting>echo hello</programlisting>\n"
		"    </sect2>\n"
		"  </sect1>\n"
		"</article>\n";
	YelpDocInfo *doc_info;
	YelpPager *pager;
	PagerWatch watch = { 0 };
	YelpPage *page;
	GtkTreeModel *sections;
	GtkTreeIter iter;

	g_assert_true (g_file_set_contents (xml_path, docbook, -1, NULL));

	doc_info = yelp_doc_info_new (uri);
	g_assert_nonnull (doc_info);
	pager = yelp_db_pager_new (doc_info);
	g_assert_nonnull (pager);

	run_pager_until_done (pager, &watch);
	g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_FINISHED);
	g_assert_cmpint (watch.error_count, ==, 0);
	g_assert_cmpint (watch.finish_count, ==, 1);
	g_assert_cmpint (watch.page_count, >=, 2);

	g_assert_cmpstr (yelp_pager_resolve_frag (pager, "details"), ==, "intro");
	g_assert_true (yelp_pager_page_contains_frag (pager, "intro", "details"));
	/* Unknown fragment resolves to NULL; page_contains_frag must return FALSE, not crash. */
	g_assert_null (yelp_pager_resolve_frag (pager, "nonexistent-frag"));
	g_assert_false (yelp_pager_page_contains_frag (pager, "intro", "nonexistent-frag"));

	sections = yelp_pager_get_sections (pager);
	g_assert_nonnull (sections);
	g_assert_true (gtk_tree_model_get_iter_first (sections, &iter));

	page = (YelpPage *) yelp_pager_get_page (pager, "intro");
	g_assert_nonnull (page);
	g_assert_nonnull (strstr (page->contents, "Remember this note."));
	g_assert_nonnull (strstr (page->contents, "echo hello"));
	render_page_in_html (page);

	g_object_unref (pager);
	yelp_doc_info_unref (doc_info);
}

static void
test_db_pager_invalid_xml_and_missing_title_xsl (void)
{
	g_autofree gchar *bad_path = g_build_filename (temp_dir, "broken.xml", NULL);
	g_autofree gchar *bad_uri = g_strconcat ("file://", bad_path, NULL);
	g_autofree gchar *ok_path = g_build_filename (temp_dir, "notitle.xml", NULL);
	g_autofree gchar *ok_uri = g_strconcat ("file://", ok_path, NULL);
	g_autofree gchar *orig_data = g_strdup (g_getenv ("YELP_DATA_DIR"));
	g_autofree gchar *partial_data = g_build_filename (temp_dir, "partial-data", NULL);
	g_autofree gchar *partial_xslt = g_build_filename (partial_data, "xslt", NULL);
	g_autofree gchar *src_db2html = g_build_filename (orig_data, "xslt", "db2html.xsl", NULL);
	g_autofree gchar *dst_db2html = g_build_filename (partial_xslt, "db2html.xsl", NULL);
	YelpDocInfo *doc_info;
	YelpPager *pager;
	PagerWatch watch = { 0 };
	GError *err;

	/* Broken XML used to crash in db_pager_parse (walker->titleStylesheet) and xslt_pager_process (params). */
	g_assert_true (g_file_set_contents (bad_path, "<article><unclosed>", -1, NULL));
	doc_info = yelp_doc_info_new (bad_uri);
	g_assert_nonnull (doc_info);
	pager = yelp_db_pager_new (doc_info);

	run_pager_until_done (pager, &watch);
	g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_ERROR);
	g_assert_cmpint (watch.error_count, >=, 1);
	err = yelp_pager_get_error (pager);
	g_assert_nonnull (err);
	g_error_free (err);
	g_object_unref (pager);
	yelp_doc_info_unref (doc_info);

	/* Missing db-title.xsl exercises node_get_title fallback ("Unknown Section") without crashing on xmlFree. */
	g_assert_cmpint (g_mkdir_with_parents (partial_xslt, 0700), ==, 0);
	g_assert_cmpint (symlink (src_db2html, dst_db2html), ==, 0);
	g_assert_true (g_file_set_contents (ok_path,
					    "<?xml version=\"1.0\"?>\n"
					    "<article id=\"root\"><sect1 id=\"s1\"><title>T</title><para>P</para></sect1></article>\n",
					    -1, NULL));

	g_setenv ("YELP_DATA_DIR", partial_data, TRUE);
	memset (&watch, 0, sizeof (watch));
	doc_info = yelp_doc_info_new (ok_uri);
	g_assert_nonnull (doc_info);
	pager = yelp_db_pager_new (doc_info);
	run_pager_until_done (pager, &watch);
	g_setenv ("YELP_DATA_DIR", orig_data, TRUE);

	g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_FINISHED);
	g_object_unref (pager);
	yelp_doc_info_unref (doc_info);
}

#ifdef ENABLE_MAN
static void
test_man_pager (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "hello.1.bz2", NULL);
	g_autofree gchar *uri = g_strconcat ("man:", path, NULL);
	const gchar *src =
		".TH HELLO 1\n"
		".SH NAME\n"
		"hello \\- pager test\n"
		".SH DESCRIPTION\n"
		"Hello from \\fBman2html\\fR.\n";
	BZFILE *bz = BZ2_bzopen (path, "wb");
	YelpDocInfo *doc_info;
	YelpPager *pager;
	PagerWatch watch = { 0 };
	YelpPage *page;

	g_assert_nonnull (bz);
	g_assert_cmpint (BZ2_bzwrite (bz, (void *) src, (int) strlen (src)), ==, (int) strlen (src));
	BZ2_bzclose (bz);

	doc_info = yelp_doc_info_new (uri);
	g_assert_nonnull (doc_info);
	pager = yelp_man_pager_new (doc_info);

	run_pager_until_done (pager, &watch);
	g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_FINISHED);

	page = (YelpPage *) yelp_pager_get_page (pager, NULL);
	g_assert_nonnull (page);
	g_assert_nonnull (strstr (page->contents, "man2html"));
	render_page_in_html (page);

	g_object_unref (pager);
	yelp_doc_info_unref (doc_info);
}
#endif

#ifdef ENABLE_INFO
static void
test_info_pager (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "demo.info", NULL);
	g_autofree gchar *uri = g_strconcat ("info:", path, NULL);
	const gchar *src =
		"This is demo.info.\n"
		"\x1f\n"
		"File: demo.info,  Node: Top,  Up: (dir)\n"
		"\n"
		"Hello from info2html.\n";
	YelpDocInfo *doc_info;
	YelpPager *pager;
	PagerWatch watch = { 0 };
	YelpPage *page;

	g_assert_true (g_file_set_contents (path, src, (gssize) strlen (src), NULL));

	doc_info = yelp_doc_info_new (uri);
	g_assert_nonnull (doc_info);
	pager = yelp_info_pager_new (doc_info);

	run_pager_until_done (pager, &watch);
	g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_FINISHED);

	page = (YelpPage *) yelp_pager_get_page (pager, NULL);
	g_assert_nonnull (page);
	g_assert_nonnull (strstr (page->contents, "Hello from info2html."));
	render_page_in_html (page);

	g_object_unref (pager);
	yelp_doc_info_unref (doc_info);
}
#endif

static void
test_toc_pager_full_and_errors (void)
{
	g_autofree gchar *orig_path = g_strdup (g_getenv ("PATH"));
	g_autofree gchar *orig_data = g_strdup (g_getenv ("YELP_DATA_DIR"));
	g_autofree gchar *bin_dir = g_build_filename (temp_dir, "mock-bin", NULL);
	g_autofree gchar *sk_prog = g_build_filename (bin_dir, "scrollkeeper-get-content-list", NULL);
	g_autofree gchar *sk_xml = g_build_filename (temp_dir, "sk-contents.xml", NULL);
	g_autofree gchar *omf_path = g_build_filename (temp_dir, "sample.omf", NULL);
	g_autofree gchar *doc_path = g_build_filename (temp_dir, "sample-doc.xml", NULL);
	g_autofree gchar *man_root = g_build_filename (temp_dir, "toc-man", NULL);
	g_autofree gchar *man1_dir = g_build_filename (man_root, "man1", NULL);
	g_autofree gchar *man_page = g_build_filename (man1_dir, "sampleman.1", NULL);
	g_autofree gchar *omf_body = NULL;
	g_autofree gchar *sk_body = NULL;
	g_autofree gchar *script = NULL;
	g_autofree gchar *new_path = NULL;
	YelpDocInfo *toc_doc;
	YelpDocInfo *omf_doc_info;
	YelpPager *pager;
	PagerWatch watch = { 0 };
	YelpPage *index_page;

	g_assert_cmpint (g_mkdir_with_parents (bin_dir, 0700), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (man1_dir, 0700), ==, 0);
	g_assert_true (g_file_set_contents (doc_path, "<?xml version=\"1.0\"?><article/>", -1, NULL));
	g_assert_true (g_file_set_contents (man_page, ".TH SAMPLEMAN 1\n", -1, NULL));

	omf_body = g_strdup_printf (
		"<?xml version=\"1.0\"?>\n"
		"<omf><resource>\n"
		"  <title>Sample Desktop Guide</title>\n"
		"  <description>A guide for testing OMF loading.</description>\n"
		"  <subject category=\"GNOME|Desktop\"/>\n"
		"  <identifier url=\"file://%s\"/>\n"
		"  <language code=\"C\"/>\n"
		"  <relation seriesid=\"test-series-001\"/>\n"
		"</resource></omf>\n",
		doc_path);
	g_assert_true (g_file_set_contents (omf_path, omf_body, -1, NULL));

	sk_body = g_strdup_printf (
		"<?xml version=\"1.0\"?>\n"
		"<ScrollKeeperContentsList>\n"
		"  <sect><doc><docomf>%s</docomf></doc></sect>\n"
		"</ScrollKeeperContentsList>\n",
		omf_path);
	g_assert_true (g_file_set_contents (sk_xml, sk_body, -1, NULL));

	script = g_strdup_printf ("#!/bin/sh\necho '%s'\n", sk_xml);
	g_assert_true (g_file_set_contents (sk_prog, script, -1, NULL));
	g_assert_cmpint (g_chmod (sk_prog, 0755), ==, 0);

	new_path = g_strconcat (bin_dir, ":", orig_path ? orig_path : "", NULL);
	g_setenv ("PATH", new_path, TRUE);
	g_setenv ("MANPATH", man_root, TRUE);

	toc_doc = yelp_doc_info_new ("x-yelp-toc:");
	pager = g_object_new (YELP_TYPE_TOC_PAGER, "document-info", toc_doc, NULL);
	run_pager_until_done (pager, &watch);

	g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_FINISHED);
	g_assert_cmpint (watch.error_count, ==, 0);
	/* Must emit finish exactly once, AFTER man pages are built. */
	g_assert_cmpint (watch.finish_count, ==, 1);
#ifdef ENABLE_MAN
	g_assert_true (watch.had_man_on_finish);
	g_assert_nonnull (yelp_pager_get_page (pager, "Man"));
#endif

	index_page = (YelpPage *) yelp_pager_get_page (pager, "index");
	g_assert_nonnull (index_page);
	render_page_in_html (index_page);

	/* toc_add_doc_info used to g_free doc_info->title and description (UAF / double-free). */
	{
		g_autofree gchar *doc_uri = g_strconcat ("file://", doc_path, NULL);
		omf_doc_info = yelp_doc_info_get (doc_uri);
		g_assert_nonnull (omf_doc_info);
		g_assert_cmpstr (yelp_doc_info_get_title (omf_doc_info), ==, "Sample Desktop Guide");
		g_assert_cmpstr (yelp_doc_info_get_description (omf_doc_info), ==,
				 "A guide for testing OMF loading.");
	}

	g_object_unref (pager);
	yelp_doc_info_unref (toc_doc);

	/* Second TOC pager with empty PATH (no scrollkeeper) and empty MANPATH:
	 * proves per-instance process_i, scrollkeeper error safety, and empty manpaths safety. */
	g_setenv ("PATH", "/nonexistent", TRUE);
	g_setenv ("MANPATH", "", TRUE);
	memset (&watch, 0, sizeof (watch));
	toc_doc = yelp_doc_info_new ("x-yelp-toc:");
	pager = g_object_new (YELP_TYPE_TOC_PAGER, "document-info", toc_doc, NULL);
	run_pager_until_done (pager, &watch);
	g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_FINISHED);
	g_assert_nonnull (yelp_pager_get_page (pager, "index"));
	g_object_unref (pager);
	yelp_doc_info_unref (toc_doc);

	/* Third TOC pager with missing toc2html.xsl: proves process_xslt error cleanup without crash. */
	{
		g_autofree gchar *nox_data = g_build_filename (temp_dir, "nox-data", NULL);
		g_autofree gchar *src_toc = g_build_filename (orig_data, "toc.xml", NULL);
		g_autofree gchar *dst_toc = g_build_filename (nox_data, "toc.xml", NULL);
		GError *err;

		g_assert_cmpint (g_mkdir_with_parents (nox_data, 0700), ==, 0);
		g_assert_cmpint (symlink (src_toc, dst_toc), ==, 0);
		g_setenv ("YELP_DATA_DIR", nox_data, TRUE);

		memset (&watch, 0, sizeof (watch));
		toc_doc = yelp_doc_info_new ("x-yelp-toc:");
		pager = g_object_new (YELP_TYPE_TOC_PAGER, "document-info", toc_doc, NULL);
		run_pager_until_done (pager, &watch);

		g_assert_cmpint (yelp_pager_get_state (pager), ==, YELP_PAGER_STATE_ERROR);
		err = yelp_pager_get_error (pager);
		g_assert_nonnull (err);
		g_error_free (err);
		g_object_unref (pager);
		yelp_doc_info_unref (toc_doc);
	}

	g_setenv ("PATH", orig_path ? orig_path : "", TRUE);
	g_setenv ("YELP_DATA_DIR", orig_data, TRUE);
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

	temp_dir = g_dir_make_tmp ("yelp-pagers-test-XXXXXX", &error);
	g_assert_no_error (error);

	moz_home = g_getenv ("MOZILLA_FIVE_HOME");
	gtk_moz_embed_set_comp_path ((char *) (moz_home ? moz_home : MOZILLA_HOME));
	profile_dir = g_build_filename (temp_dir, "mozilla-profile", NULL);
	g_assert_cmpint (g_mkdir_with_parents (profile_dir, 0700), ==, 0);
	gtk_moz_embed_set_profile_path (profile_dir, "yelp-pagers");

	g_test_add_func ("/yelp/pagers/docbook-and-null-frag", test_db_pager_and_null_frag);
	g_test_add_func ("/yelp/pagers/docbook-errors", test_db_pager_invalid_xml_and_missing_title_xsl);
#ifdef ENABLE_MAN
	g_test_add_func ("/yelp/pagers/man", test_man_pager);
#endif
#ifdef ENABLE_INFO
	g_test_add_func ("/yelp/pagers/info", test_info_pager);
#endif
	g_test_add_func ("/yelp/pagers/toc", test_toc_pager_full_and_errors);

	rc = g_test_run ();

	rm_rf (temp_dir);
	g_free (temp_dir);
	gnome_vfs_shutdown ();

	return rc;
}
