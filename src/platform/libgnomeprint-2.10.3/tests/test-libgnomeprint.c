#include <config.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <glib.h>
#include <glib/gstdio.h>
#include <pango/pangofc-font.h>
#include <pango/pangoft2.h>

#define GNOME_PRINT_UNSTABLE_API
#include <libgnomeprint/gnome-print.h>
#include <libgnomeprint/gnome-print-config.h>
#include <libgnomeprint/gnome-print-encode.h>
#include <libgnomeprint/gnome-print-meta.h>
#include <libgnomeprint/gnome-print-pango.h>
#include <libgnomeprint/gnome-print-private.h>
#include <libgnomeprint/gnome-print-pdf-private.h>
#include <libgnomeprint/gnome-print-transport.h>
#include <libgnomeprint/gnome-font.h>
#include <libgnomeprint/gnome-font-private.h>
#include <libgnomeprint/gnome-rfont.h>
#include <libgnomeprint/gpa/gpa-node.h>
#include <libgnomeprint/gpa/gpa-reference.h>
#include <libgnomeprint/gpa/gpa-state.h>
#include <libgnomeprint/gpa/gpa-utils.h>
#include <libgnomeprint/ttsubset/gnome-print-tt-subset.h>
#include <libgnomeprint/ttsubset/ttcr.h>

static gboolean
ignore_expected_log (const gchar *log_domain,
		     GLogLevelFlags log_level,
		     const gchar *message,
		     gpointer user_data)
{
	return FALSE;
}

static void
test_r270_matrix (void)
{
	GnomePrintConfig *config;
	gdouble t[6] = { 0 };
	gboolean ok;
	gdouble x, y;

	config = gnome_print_config_default ();
	g_assert_nonnull (config);

	g_assert_true (gnome_print_config_set (
		config,
		(const guchar *) GNOME_PRINT_KEY_PAPER_ORIENTATION,
		(const guchar *) "R270"));

	ok = gnome_print_config_get_transform (
		config,
		(const guchar *) GNOME_PRINT_KEY_PAPER_ORIENTATION_MATRIX,
		t);
	g_assert_true (ok);
	g_assert_cmpfloat_with_epsilon (t[0], 0.0, 1e-6);
	g_assert_cmpfloat_with_epsilon (t[1], 1.0, 1e-6);
	g_assert_cmpfloat_with_epsilon (t[2], -1.0, 1e-6);
	g_assert_cmpfloat_with_epsilon (t[3], 0.0, 1e-6);
	g_assert_cmpfloat_with_epsilon (t[4], 1.0, 1e-6);
	g_assert_cmpfloat_with_epsilon (t[5], 0.0, 1e-6);

	/* Unit square corner (0, 1) should map inside [0, 1] x [0, 1] */
	x = 0.0 * t[0] + 1.0 * t[2] + t[4];
	y = 0.0 * t[1] + 1.0 * t[3] + t[5];
	g_assert_cmpfloat_with_epsilon (x, 0.0, 1e-6);
	g_assert_cmpfloat_with_epsilon (y, 0.0, 1e-6);

	gnome_print_config_unref (config);
}

static void
test_config_compat (void)
{
	GnomePrintConfig *config;
	guchar *val;

	config = gnome_print_config_default ();
	g_assert_nonnull (config);

	g_assert_true (gnome_print_config_set (
		config,
		(const guchar *) GNOME_PRINT_KEY_OUTPUT_FILENAME,
		(const guchar *) "compat-check.ps"));

	val = gnome_print_config_get (
		config,
		(const guchar *) "Settings.Transport.Backend.FileName");
	g_assert_nonnull (val);
	g_assert_cmpstr ((const char *) val, ==, "compat-check.ps");
	g_free (val);

	gnome_print_config_unref (config);
}

static void
test_config_get_option (void)
{
	GnomePrintConfig *config;
	GnomePrintConfigOption opts[] = {
		{ "R0", "Portrait", 1 },
		{ "R90", "Landscape", 2 },
		{ NULL, NULL, 0 }
	};
	gint idx = -1;

	config = gnome_print_config_default ();
	g_assert_nonnull (config);

	/* Missing key must return FALSE cleanly, not crash in strcmp(id, NULL) */
	g_assert_false (gnome_print_config_get_option (
		config, (const guchar *) "Settings.NoSuchKey.Here", opts, &idx));
	g_assert_cmpint (idx, ==, 0);

	/* Existing key must match and free its temporary value */
	g_assert_true (gnome_print_config_set (
		config,
		(const guchar *) GNOME_PRINT_KEY_PAPER_ORIENTATION,
		(const guchar *) "R90"));
	g_assert_true (gnome_print_config_get_option (
		config, (const guchar *) GNOME_PRINT_KEY_PAPER_ORIENTATION, opts, &idx));
	g_assert_cmpint (idx, ==, 2);

	gnome_print_config_unref (config);
}

static void
test_config_get_transform_null (void)
{
	GnomePrintConfig *config;
	gboolean ok;

	config = gnome_print_config_default ();
	g_assert_nonnull (config);

	g_test_expect_message ("GnomePrint", G_LOG_LEVEL_CRITICAL, "*transform != NULL*");
	ok = gnome_print_config_get_transform (
		config,
		(const guchar *) GNOME_PRINT_KEY_PAPER_ORIENTATION_MATRIX,
		NULL);
	g_test_assert_expected_messages ();
	g_assert_false (ok);

	gnome_print_config_unref (config);
}

static void
test_ttcr_cmap_memmove (void)
{
	TrueTypeTable *cmap;
	guint8 *raw = NULL;
	guint32 len = 0;
	guint32 tag = 0;
	guint16 num_tables;
	guint32 id0, id1, id2;
	guint32 off0, off1, off2;

	cmap = TrueTypeTableNew_cmap ();
	g_assert_nonnull (cmap);

	/* Insert in strictly descending subtable ID order so every insert shifts existing entries */
	cmapAdd (cmap, 0x00030001, 'A', 10);
	cmapAdd (cmap, 0x00020000, 'B', 20);
	cmapAdd (cmap, 0x00010000, 'C', 30);

	g_assert_cmpint (GetRawData (cmap, &raw, &len, &tag), ==, TTCR_OK);
	g_assert_nonnull (raw);
	g_assert_cmpuint (len, >=, 4 + 3 * 8 + 3 * 262);

	num_tables = ((guint16) raw[2] << 8) | raw[3];
	g_assert_cmpuint (num_tables, ==, 3);

	/* Subtable records start at byte 4, 8 bytes each: 4-byte platform/encoding id + 4-byte offset */
	id0 = ((guint32) raw[4] << 24) | ((guint32) raw[5] << 16) | ((guint32) raw[6] << 8) | raw[7];
	off0 = ((guint32) raw[8] << 24) | ((guint32) raw[9] << 16) | ((guint32) raw[10] << 8) | raw[11];
	id1 = ((guint32) raw[12] << 24) | ((guint32) raw[13] << 16) | ((guint32) raw[14] << 8) | raw[15];
	off1 = ((guint32) raw[16] << 24) | ((guint32) raw[17] << 16) | ((guint32) raw[18] << 8) | raw[19];
	id2 = ((guint32) raw[20] << 24) | ((guint32) raw[21] << 16) | ((guint32) raw[22] << 8) | raw[23];
	off2 = ((guint32) raw[24] << 24) | ((guint32) raw[25] << 16) | ((guint32) raw[26] << 8) | raw[27];

	g_assert_cmphex (id0, ==, 0x00010000);
	g_assert_cmphex (id1, ==, 0x00020000);
	g_assert_cmphex (id2, ==, 0x00030001);

	/* Verify each format-0 subtable preserved its character->glyph mapping */
	g_assert_cmpuint (raw[off0 + 6 + 'C'], ==, 30);
	g_assert_cmpuint (raw[off1 + 6 + 'B'], ==, 20);
	g_assert_cmpuint (raw[off2 + 6 + 'A'], ==, 10);

	TrueTypeTableDispose (cmap);
}

static void
test_pango_pixel_size_fallback (void)
{
	GnomePrintContext *meta;
	PangoFontMap *fontmap;
	PangoContext *ctx;
	PangoLayout *layout;
	PangoLayoutIter *iter;
	PangoLayoutRun *run;
	PangoFontDescription *desc;
	FcPattern *pat;
	double saved_size = 0.0;
	gboolean had_size;
	double pixel_size = 0.0;
	gint len_before, len_after;

	meta = gnome_print_meta_new ();
	g_assert_nonnull (meta);
	gnome_print_beginpage (meta, (const guchar *) "1");

	fontmap = gnome_print_pango_font_map_new ();
	ctx = gnome_print_pango_create_context (fontmap);
	layout = pango_layout_new (ctx);
	desc = pango_font_description_from_string ("Sans 12");
	pango_layout_set_font_description (layout, desc);
	pango_layout_set_text (layout, "Hello", -1);

	iter = pango_layout_get_iter (layout);
	run = pango_layout_iter_get_run (iter);
	g_assert_nonnull (run);
	g_assert_true (PANGO_IS_FC_FONT (run->item->analysis.font));

	pat = pango_fc_font_get_pattern (PANGO_FC_FONT (run->item->analysis.font));
	g_assert_nonnull (pat);

	had_size = (FcPatternGetDouble (pat, FC_SIZE, 0, &saved_size) == FcResultMatch);
	if (FcPatternGetDouble (pat, FC_PIXEL_SIZE, 0, &pixel_size) != FcResultMatch)
		FcPatternAddDouble (pat, FC_PIXEL_SIZE, 12.0);
	FcPatternDel (pat, FC_SIZE);

	len_before = gnome_print_meta_get_length (GNOME_PRINT_META (meta));
	gnome_print_moveto (meta, 72, 700);
	gnome_print_pango_glyph_string (meta, run->item->analysis.font, run->glyphs);
	len_after = gnome_print_meta_get_length (GNOME_PRINT_META (meta));

	if (had_size)
		FcPatternAddDouble (pat, FC_SIZE, saved_size);

	g_assert_cmpint (len_after, >, len_before);

	pango_layout_iter_free (iter);
	pango_font_description_free (desc);
	g_object_unref (layout);
	g_object_unref (ctx);
	g_object_unref (fontmap);
	gnome_print_showpage (meta);
	gnome_print_context_close (meta);
	g_object_unref (meta);
}

static void
test_gpa_dump_empty_reference (void)
{
	GPANode *ref;

	ref = GPA_NODE (gpa_reference_new_emtpy ((const guchar *) "EmptyRef"));
	g_assert_nonnull (ref);
	/* Must not crash when following references on an empty GPAReference */
	gpa_utils_dump_tree (ref, 2);
	gpa_node_unref (ref);
}

static void
mark_destroyed_cb (gpointer data)
{
	gboolean *flag = (gboolean *) data;
	*flag = TRUE;
}

static void
test_gpa_state_finalize (void)
{
	GPAState *state;
	gboolean finalized = FALSE;

	state = gpa_state_new ("TestState");
	g_assert_nonnull (state);
	g_object_set_data_full (G_OBJECT (state), "finalize-probe", &finalized, mark_destroyed_cb);

	/* Finalizing GPAState must chain to parent GPANode/GObject finalize and run qdata destroy */
	gpa_node_unref (GPA_NODE (state));
	g_assert_true (finalized);
}

static void
test_pdf_t1_bad_pfa_and_pfb (void)
{
	GnomePrintConfig *config;
	GnomePrintContext *pc;
	gchar *pfa_path = NULL;
	gchar *pfb_path = NULL;
	gchar *out_path = NULL;
	gint fd;
	gint obj_num = -1;
	gint ret;
	const guchar bad_pfb[] = { 0x80, 0x01, 0x01, 0x00, 0x00, 0x80, 'A', 'B' };

	fd = g_file_open_tmp ("lgp-bad-XXXXXX.pfa", &pfa_path, NULL);
	g_assert_cmpint (fd, >=, 0);
	g_assert_cmpint (write (fd, "%!PS-AdobeFont-1.0\n/no-eexec-here\n", 34), ==, 34);
	close (fd);

	fd = g_file_open_tmp ("lgp-bad-XXXXXX.pfb", &pfb_path, NULL);
	g_assert_cmpint (fd, >=, 0);
	g_assert_cmpint (write (fd, bad_pfb, sizeof (bad_pfb)), ==, (gssize) sizeof (bad_pfb));
	close (fd);

	fd = g_file_open_tmp ("lgp-out-XXXXXX.pdf", &out_path, NULL);
	g_assert_cmpint (fd, >=, 0);
	close (fd);

	config = gnome_print_config_default ();
	gnome_print_config_set (config, (const guchar *) GNOME_PRINT_KEY_OUTPUT_FILENAME, (const guchar *) out_path);
	gnome_print_config_set (config, (const guchar *) "Printer", (const guchar *) "PDF");
	pc = gnome_print_context_new (config);
	g_assert_nonnull (pc);

	g_test_log_set_fatal_handler (ignore_expected_log, NULL);
	ret = gnome_print_pdf_t1_embed ((GnomePrintPdf *) pc, (const guchar *) pfa_path, &obj_num);
	g_assert_cmpint (ret, !=, GNOME_PRINT_OK);

	ret = gnome_print_pdf_t1_embed ((GnomePrintPdf *) pc, (const guchar *) pfb_path, &obj_num);
	g_assert_cmpint (ret, !=, GNOME_PRINT_OK);
	g_test_log_set_fatal_handler (NULL, NULL);

	gnome_print_beginpage (pc, (const guchar *) "1");
	gnome_print_showpage (pc);
	gnome_print_context_close (pc);
	g_object_unref (pc);
	gnome_print_config_unref (config);

	g_unlink (pfa_path);
	g_unlink (pfb_path);
	g_unlink (out_path);
	g_free (pfa_path);
	g_free (pfb_path);
	g_free (out_path);
}

static void
test_tt_missing_font (void)
{
	GnomePrintBuffer b = { 0 };
	unsigned char *subfont_file = NULL;
	unsigned short glyphs[2] = { 0, 1 };
	unsigned char enc[2] = { 0, 1 };
	GnomePrintConfig *config;
	GnomePrintContext *pc;
	GnomeFontFace *face;
	GnomeFontPsObject *pso;
	GnomePrintPdfFont pdf_font;
	gint code_to_glyph[256];
	gint obj_num = -1;
	gchar *out_path = NULL;
	gint fd;
	gint ret;

	g_test_log_set_fatal_handler (ignore_expected_log, NULL);

	g_assert_cmpint (gnome_print_buffer_mmap (&b, NULL), !=, GNOME_PRINT_OK);

	gnome_print_pdf_tt_create_subfont (
		(const unsigned char *) "/nonexistent/lgp-missing.ttf",
		&subfont_file, glyphs, enc, 2);
	g_assert_null (subfont_file);

	fd = g_file_open_tmp ("lgp-tt-out-XXXXXX.pdf", &out_path, NULL);
	g_assert_cmpint (fd, >=, 0);
	close (fd);

	config = gnome_print_config_default ();
	gnome_print_config_set (config, (const guchar *) GNOME_PRINT_KEY_OUTPUT_FILENAME, (const guchar *) out_path);
	gnome_print_config_set (config, (const guchar *) "Printer", (const guchar *) "PDF");
	pc = gnome_print_context_new (config);
	g_assert_nonnull (pc);

	face = gnome_font_face_find_closest ((const guchar *) "Sans");
	g_assert_nonnull (face);
	pso = gnome_font_face_pso_new (face, NULL, 0);
	g_assert_nonnull (pso);
	memset (&pdf_font, 0, sizeof (pdf_font));
	memset (code_to_glyph, 0, sizeof (code_to_glyph));
	pdf_font.face = face;
	pdf_font.pso = pso;
	pdf_font.code_to_glyph = code_to_glyph;

	ret = gnome_print_pdf_tt_subset_embed (
		(GnomePrintPdf *) pc,
		&pdf_font,
		(const guchar *) "/nonexistent/lgp-missing.ttf",
		&obj_num);
	g_assert_cmpint (ret, !=, GNOME_PRINT_OK);

	g_test_log_set_fatal_handler (NULL, NULL);

	gnome_font_face_pso_free (pso);
	gnome_font_face_unref (face);
	gnome_print_beginpage (pc, (const guchar *) "1");
	gnome_print_showpage (pc);
	gnome_print_context_close (pc);
	g_object_unref (pc);
	gnome_print_config_unref (config);
	g_unlink (out_path);
	g_free (out_path);
}

static void
test_ascii85_decode_and_msb (void)
{
	const guchar high_bytes[4] = { 0xff, 0xfe, 0xfd, 0xfc };
	guchar encoded[64] = { 0 };
	guchar decoded[64] = { 0 };
	guchar *tiny;
	gint enc_len, dec_len;

	/* Encoding high-bit bytes exercises unsigned 24-bit left shift */
	enc_len = gnome_print_encode_ascii85 (high_bytes, encoded, 4);
	g_assert_cmpint (enc_len, >, 2);
	dec_len = gnome_print_decode_ascii85 (encoded, decoded, enc_len);
	g_assert_cmpint (dec_len, ==, 4);
	g_assert_cmpmem (decoded, 4, high_bytes, 4);

	/* Invalid input without ~> into a tiny 4-byte buffer must return 0 and not overflow */
	tiny = g_malloc0 (4);
	g_test_log_set_fatal_handler (ignore_expected_log, NULL);
	g_assert_cmpint (gnome_print_decode_ascii85 ((const guchar *) "x", tiny, 1), ==, 0);
	g_assert_cmpint (gnome_print_decode_ascii85 ((const guchar *) "bad", tiny, 3), ==, 0);
	g_test_log_set_fatal_handler (NULL, NULL);
	g_free (tiny);
}

static void
test_rfont_graymap_no_leak (void)
{
	gdouble identity[6] = { 1.0, 0.0, 0.0, 1.0, 0.0, 0.0 };
	guchar buf[64 * 64 * 4];
	gdouble sizes[2] = { 2.0, 20.0 };
	guint i;

	memset (buf, 0, sizeof (buf));

	for (i = 0; i < G_N_ELEMENTS (sizes); i++) {
		GnomeFont *font;
		GnomeRFont *rfont;
		gint glyph;

		font = gnome_font_find_closest ((const guchar *) "Sans", sizes[i]);
		g_assert_nonnull (font);
		rfont = gnome_font_get_rfont (font, identity);
		g_assert_nonnull (rfont);

		glyph = gnome_font_lookup_default (font, 'A');
		gnome_rfont_render_glyph_rgba8 (rfont, glyph, 0xffffffff, 10.0, 30.0, buf, 64, 64, 64 * 4, 0);

		g_object_unref (rfont);
		gnome_font_unref (font);
	}
}

static void
test_transport_missing_symbol_no_uaf (void)
{
	GnomePrintConfig *config;
	GnomePrintTransport *t;

	config = gnome_print_config_default ();
	g_assert_nonnull (config);

	g_assert_true (gnome_print_config_set (
		config,
		(const guchar *) "Settings.Transport.Backend.Module",
		(const guchar *) "libgnomeprintlpd.so"));

	g_test_log_set_fatal_handler (ignore_expected_log, NULL);
	t = gnome_print_transport_new (config);
	g_assert_null (t);
	/* Second call must not reuse a closed GModule* from the cache */
	t = gnome_print_transport_new (config);
	g_assert_null (t);
	g_test_log_set_fatal_handler (NULL, NULL);

	gnome_print_config_unref (config);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/libgnomeprint/r270_matrix", test_r270_matrix);
	g_test_add_func ("/libgnomeprint/config_compat", test_config_compat);
	g_test_add_func ("/libgnomeprint/config_get_option", test_config_get_option);
	g_test_add_func ("/libgnomeprint/config_get_transform_null", test_config_get_transform_null);
	g_test_add_func ("/libgnomeprint/ttcr_cmap_memmove", test_ttcr_cmap_memmove);
	g_test_add_func ("/libgnomeprint/pango_pixel_size_fallback", test_pango_pixel_size_fallback);
	g_test_add_func ("/libgnomeprint/gpa_dump_empty_reference", test_gpa_dump_empty_reference);
	g_test_add_func ("/libgnomeprint/gpa_state_finalize", test_gpa_state_finalize);
	g_test_add_func ("/libgnomeprint/pdf_t1_bad_pfa_and_pfb", test_pdf_t1_bad_pfa_and_pfb);
	g_test_add_func ("/libgnomeprint/tt_missing_font", test_tt_missing_font);
	g_test_add_func ("/libgnomeprint/ascii85_decode_and_msb", test_ascii85_decode_and_msb);
	g_test_add_func ("/libgnomeprint/rfont_graymap_no_leak", test_rfont_graymap_no_leak);
	g_test_add_func ("/libgnomeprint/transport_missing_symbol_no_uaf", test_transport_missing_symbol_no_uaf);

	return g_test_run ();
}
