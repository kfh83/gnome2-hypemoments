#include <config.h>

#include <glib.h>
#include <glib/gstdio.h>
#include <libgnomevfs/gnome-vfs.h>
#include <string.h>

#include "yelp-utils.h"

static gchar *temp_dir = NULL;

static void
test_file_and_fragments (void)
{
	g_autofree gchar *html_path = g_build_filename (temp_dir, "page.html", NULL);
	g_autofree gchar *xml_path = g_build_filename (temp_dir, "book.xml", NULL);
	g_autofree gchar *html_uri = g_strconcat ("file://", html_path, "#sec1", NULL);
	g_autofree gchar *xml_uri = g_strconcat ("file://", xml_path, NULL);
	g_autofree gchar *frag = NULL;
	g_autofree gchar *fname = NULL;
	g_autofree gchar *rel = NULL;
	YelpDocInfo *doc;

	g_assert_true (g_file_set_contents (html_path, "<html><body>Hi</body></html>", -1, NULL));
	g_assert_true (g_file_set_contents (xml_path, "<?xml version=\"1.0\"?><article/>", -1, NULL));

	frag = yelp_uri_get_fragment (html_uri);
	g_assert_cmpstr (frag, ==, "sec1");
	g_clear_pointer (&frag, g_free);

	frag = yelp_uri_get_fragment ("ghelp:my-doc?intro");
	g_assert_cmpstr (frag, ==, "intro");
	g_clear_pointer (&frag, g_free);

	frag = yelp_uri_get_fragment ("x-yelp-toc:Desktop");
	g_assert_cmpstr (frag, ==, "Desktop");
	g_clear_pointer (&frag, g_free);

	doc = yelp_doc_info_new (html_uri);
	g_assert_nonnull (doc);
	g_assert_cmpint (yelp_doc_info_get_type (doc), ==, YELP_DOC_TYPE_HTML);
	fname = yelp_doc_info_get_filename (doc);
	g_assert_cmpstr (fname, ==, html_path);
	g_clear_pointer (&fname, g_free);
	yelp_doc_info_unref (doc);

	doc = yelp_doc_info_new (xml_uri);
	g_assert_nonnull (doc);
	g_assert_cmpint (yelp_doc_info_get_type (doc), ==, YELP_DOC_TYPE_DOCBOOK_XML);
	yelp_doc_info_set_id (doc, "id1");
	yelp_doc_info_set_title (doc, "Title");
	yelp_doc_info_set_description (doc, "Desc");
	yelp_doc_info_set_category (doc, "GNOME|Desktop");
	yelp_doc_info_set_language (doc, "C");
	g_assert_cmpstr (yelp_doc_info_get_id (doc), ==, "id1");
	g_assert_cmpstr (yelp_doc_info_get_title (doc), ==, "Title");
	g_assert_cmpstr (yelp_doc_info_get_description (doc), ==, "Desc");
	g_assert_cmpstr (yelp_doc_info_get_category (doc), ==, "GNOME|Desktop");
	g_assert_cmpstr (yelp_doc_info_get_language (doc), ==, "C");
	yelp_doc_info_unref (doc);

	rel = yelp_uri_get_relative (html_uri, "other.html");
	g_assert_nonnull (rel);
	g_assert_true (g_str_has_suffix (rel, "/other.html"));
}

static void
test_man_uri_and_unclosed_paren (void)
{
	g_autofree gchar *man1_dir = g_build_filename (temp_dir, "man", "man1", NULL);
	g_autofree gchar *man_root = g_build_filename (temp_dir, "man", NULL);
	g_autofree gchar *man_file = g_build_filename (man1_dir, "frobnicate.1", NULL);
	g_autofree gchar *fname = NULL;
	YelpDocInfo *doc;

	g_assert_cmpint (g_mkdir_with_parents (man1_dir, 0700), ==, 0);
	g_assert_true (g_file_set_contents (man_file, ".TH FROBNICATE 1\n", -1, NULL));

	g_setenv ("MANPATH", man_root, TRUE);

	doc = yelp_doc_info_new ("man:frobnicate(1)");
	g_assert_nonnull (doc);
	g_assert_cmpint (yelp_doc_info_get_type (doc), ==, YELP_DOC_TYPE_MAN);
	fname = yelp_doc_info_get_filename (doc);
	g_assert_cmpstr (fname, ==, man_file);
	g_clear_pointer (&fname, g_free);
	yelp_doc_info_unref (doc);

	/* Unclosed parenthesis used to dereference NULL man_num[0]. */
	doc = yelp_doc_info_new ("man:frobnicate(1");
	g_assert_nonnull (doc);
	yelp_doc_info_unref (doc);

	/* Empty MANPATH must not crash. */
	g_setenv ("MANPATH", "", TRUE);
	doc = yelp_doc_info_new ("man:frobnicate(1)");
	g_assert_null (doc);
}

static void
test_info_and_external_uris (void)
{
	g_autofree gchar *info_dir = g_build_filename (temp_dir, "info", NULL);
	g_autofree gchar *info_file = g_build_filename (info_dir, "sample.info", NULL);
	g_autofree gchar *fname = NULL;
	YelpDocInfo *doc;

	g_assert_cmpint (g_mkdir_with_parents (info_dir, 0700), ==, 0);
	g_assert_true (g_file_set_contents (info_file, "Info\n", -1, NULL));

	g_setenv ("INFOPATH", info_dir, TRUE);

	doc = yelp_doc_info_new ("info:sample");
	g_assert_nonnull (doc);
	g_assert_cmpint (yelp_doc_info_get_type (doc), ==, YELP_DOC_TYPE_INFO);
	fname = yelp_doc_info_get_filename (doc);
	g_assert_cmpstr (fname, ==, info_file);
	g_clear_pointer (&fname, g_free);
	yelp_doc_info_unref (doc);

	doc = yelp_doc_info_new ("info:(sample)Top");
	g_assert_nonnull (doc);
	yelp_doc_info_unref (doc);

	doc = yelp_doc_info_new ("info:(unclosed");
	g_assert_null (doc);

	doc = yelp_doc_info_new ("http://example.org/help");
	g_assert_nonnull (doc);
	g_assert_cmpint (yelp_doc_info_get_type (doc), ==, YELP_DOC_TYPE_EXTERNAL);
	g_assert_null (yelp_doc_info_get_filename (doc));
	yelp_doc_info_unref (doc);

	doc = yelp_doc_info_new ("x-yelp-toc:");
	g_assert_nonnull (doc);
	g_assert_cmpint (yelp_doc_info_get_type (doc), ==, YELP_DOC_TYPE_TOC);
	fname = yelp_doc_info_get_filename (doc);
	g_assert_nonnull (fname);
	g_assert_true (g_str_has_suffix (fname, "/toc.xml"));
	yelp_doc_info_unref (doc);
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
	g_assert_true (gnome_vfs_init ());

	temp_dir = g_dir_make_tmp ("yelp-uri-test-XXXXXX", &error);
	g_assert_no_error (error);

	g_test_add_func ("/yelp/uri/file-and-fragments", test_file_and_fragments);
	g_test_add_func ("/yelp/uri/man", test_man_uri_and_unclosed_paren);
	g_test_add_func ("/yelp/uri/info-and-external", test_info_and_external_uris);

	rc = g_test_run ();

	rm_rf (temp_dir);
	g_free (temp_dir);
	gnome_vfs_shutdown ();

	return rc;
}
