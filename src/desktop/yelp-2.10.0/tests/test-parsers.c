#include <config.h>

#include <bzlib.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <libgnomevfs/gnome-vfs.h>
#include <libxml/tree.h>
#include <string.h>
#include <zlib.h>

#ifdef ENABLE_INFO
#include "yelp-info-parser.h"
#endif
#ifdef ENABLE_MAN
#include "yelp-man-parser.h"
#endif
#include "yelp-utils.h"

static gchar *temp_dir = NULL;

#ifdef ENABLE_MAN
static void
write_bz2_file (const gchar *path, const gchar *data, gsize len)
{
	BZFILE *bz = BZ2_bzopen (path, "wb");
	g_assert_nonnull (bz);
	g_assert_cmpint (BZ2_bzwrite (bz, (void *) data, (int) len), ==, (int) len);
	BZ2_bzclose (bz);
}
#endif

#ifdef ENABLE_INFO
static void
write_gz_file (const gchar *path, const gchar *data, gsize len)
{
	gzFile gz = gzopen (path, "wb");
	g_assert_nonnull (gz);
	g_assert_cmpint (gzwrite (gz, data, (unsigned int) len), ==, (int) len);
	g_assert_cmpint (gzclose (gz), ==, Z_OK);
}
#endif

#ifdef ENABLE_MAN
static void
test_man_parser_basic_and_doc (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "demo.1.bz2", NULL);
	g_autofree gchar *uri = g_strconcat ("man:", path, NULL);
	const gchar *man_src =
		".TH DEMO 1 \"2025-01-01\" \"Yelp Test\" \"User Commands\"\n"
		".SH NAME\n"
		"demo \\- a test manual page\n"
		".SH DESCRIPTION\n"
		"See \\fBbold\\fR and \\fIitalic\\fP and ls(1) \\(co 2025.\n"
		".TP\n"
		"\\fB\\-v\\fR\n"
		"Verbose mode.\n"
		".TS\n"
		"tab(\t);\n"
		"l l.\n"
		"Col1\tCol2\n"
		".TE\n"
		".TP\n";
	YelpManParser *parser;
	YelpDocInfo *doc_info;
	xmlDocPtr doc;
	xmlChar *dump = NULL;
	int dump_len = 0;

	write_bz2_file (path, man_src, strlen (man_src));

	doc_info = yelp_doc_info_new (uri);
	g_assert_nonnull (doc_info);
	g_assert_cmpint (yelp_doc_info_get_type (doc_info), ==, YELP_DOC_TYPE_MAN);

	/* Exercises both 64-bit gsize length and yelp_man_parser_parse_doc fix, plus .TP at EOF. */
	parser = yelp_man_parser_new ();
	doc = yelp_man_parser_parse_doc (parser, doc_info);
	g_assert_nonnull (doc);

	xmlDocDumpMemory (doc, &dump, &dump_len);
	g_assert_nonnull (dump);
	g_assert_nonnull (strstr ((const char *) dump, "<Title>DEMO</Title>"));
	g_assert_nonnull (strstr ((const char *) dump, "<SH>NAME</SH>"));
	g_assert_nonnull (strstr ((const char *) dump, "<fB>bold</fB>"));
	g_assert_nonnull (strstr ((const char *) dump, "man:ls(1)"));
	g_assert_nonnull (strstr ((const char *) dump, "<CELL>Col1</CELL>"));

	xmlFree (dump);
	xmlFreeDoc (doc);
	yelp_man_parser_free (parser);
	yelp_doc_info_unref (doc_info);

	/* Missing file must return NULL and free cleanly. */
	parser = yelp_man_parser_new ();
	g_assert_null (yelp_man_parser_parse_file (parser, "/nonexistent/manpage.1"));
	yelp_man_parser_free (parser);
}
#endif

#ifdef ENABLE_INFO
static void
test_info_parser_no_tag_table (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "small.info", NULL);
	const gchar *info_src =
		"This is small.info, produced by test.\n"
		"\x1f\n"
		"File: small.info,  Node: Top,  Next: Intro,  Up: (dir)\n"
		"\n"
		"Welcome to Small Info.\n"
		"\x1f\n"
		"File: small.info,  Node: Intro,  Prev: Top,  Up: Top\n"
		"\n"
		"Introductory chapter body.\n";
	GtkTreeStore *tree;
	xmlDocPtr doc;
	xmlChar *dump = NULL;
	int dump_len = 0;

	g_assert_true (g_file_set_contents (path, info_src, (gssize) strlen (info_src), NULL));

	/* Previously crashed on uninitialized nodes2offsets and 64-bit int len stack smash. */
	tree = yelp_info_parser_parse_file (path);
	g_assert_nonnull (tree);

	doc = yelp_info_parser_parse_tree (tree);
	g_assert_nonnull (doc);

	xmlDocDumpMemory (doc, &dump, &dump_len);
	g_assert_nonnull (dump);
	g_assert_nonnull (strstr ((const char *) dump, "name=\"Top\""));
	g_assert_nonnull (strstr ((const char *) dump, "name=\"Intro\""));
	g_assert_nonnull (strstr ((const char *) dump, "Introductory chapter body."));

	xmlFree (dump);
	xmlFreeDoc (doc);
	g_object_unref (tree);
}

static void
test_info_parser_tag_table_and_indirect (void)
{
	g_autofree gchar *sub_path = g_build_filename (temp_dir, "multi.info-1.gz", NULL);
	g_autofree gchar *top_path = g_build_filename (temp_dir, "multi.info", NULL);
	const gchar *sub_preamble = "Subfile preamble.\n";
	const gchar *node_top =
		"File: multi.info,  Node: Top,  Next: Chapter 1,  Up: (dir)\n"
		"\n"
		"Top node text.\n";
	const gchar *node_ch1 =
		"File: multi.info,  Node: Chapter 1,  Prev: Top,  Up: Top\n"
		"\n"
		"Chapter one text.\n";
	const gchar *node_sec1 =
		"File: multi.info,  Node: Section 1.1,  Up: Chapter 1\n"
		"\n"
		"Nested section text.\n";
	g_autofree gchar *sub_content = NULL;
	g_autofree gchar *top_content = NULL;
	int off_top = 100;
	int off_ch1 = off_top + 2 + (int) strlen (node_top);
	int off_sec1 = off_ch1 + 2 + (int) strlen (node_ch1);
	GtkTreeStore *tree;
	xmlDocPtr doc;
	xmlChar *dump = NULL;
	int dump_len = 0;

	sub_content = g_strconcat (sub_preamble,
				   "\x1f\n", node_top,
				   "\x1f\n", node_ch1,
				   "\x1f\n", node_sec1,
				   NULL);
	write_gz_file (sub_path, sub_content, strlen (sub_content));

	top_content = g_strdup_printf (
		"This is multi.info.\n"
		"\x1f\n"
		"Indirect:\n"
		"multi.info-1: %d\n"
		"\x1f\n"
		"Tag Table:\n"
		"(Indirect)\n"
		"Node: Top\x7f%d\n"
		"Node: Chapter 1\x7f%d\n"
		"Node: Section 1.1\x7f%d\n"
		"\x1f\n"
		"End Tag Table\n",
		off_top, off_top, off_ch1, off_sec1);
	g_assert_true (g_file_set_contents (top_path, top_content, (gssize) strlen (top_content), NULL));

	/* Exercises indirect map heap off-by-one fix and relative directory lookup. */
	tree = yelp_info_parser_parse_file (top_path);
	g_assert_nonnull (tree);

	doc = yelp_info_parser_parse_tree (tree);
	g_assert_nonnull (doc);

	xmlDocDumpMemory (doc, &dump, &dump_len);
	g_assert_nonnull (dump);
	g_assert_nonnull (strstr ((const char *) dump, "name=\"Top\""));
	g_assert_nonnull (strstr ((const char *) dump, "name=\"Chapter 1\""));
	g_assert_nonnull (strstr ((const char *) dump, "name=\"Section 1.1\""));
	g_assert_nonnull (strstr ((const char *) dump, "Nested section text."));

	xmlFree (dump);
	xmlFreeDoc (doc);
	g_object_unref (tree);

	/* Missing info file must return NULL cleanly. */
	g_assert_null (yelp_info_parser_parse_file ("/nonexistent/foo.info"));
}
#endif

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

	temp_dir = g_dir_make_tmp ("yelp-parsers-test-XXXXXX", &error);
	g_assert_no_error (error);

#ifdef ENABLE_MAN
	g_test_add_func ("/yelp/parsers/man", test_man_parser_basic_and_doc);
#endif
#ifdef ENABLE_INFO
	g_test_add_func ("/yelp/parsers/info-no-tag-table", test_info_parser_no_tag_table);
	g_test_add_func ("/yelp/parsers/info-indirect", test_info_parser_tag_table_and_indirect);
#endif

	rc = g_test_run ();

	rm_rf (temp_dir);
	g_free (temp_dir);
	gnome_vfs_shutdown ();

	return rc;
}
