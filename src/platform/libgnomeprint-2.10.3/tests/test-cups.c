#include <config.h>

#include <stdio.h>
#include <string.h>
#include <glib/gstdio.h>

/* Include the CUPS backend implementation directly to unit-test XML generation,
 * option/status conversion, and transport error paths without a live CUPS server. */
#include "../libgnomeprint/modules/cups/gnome-print-cups.c"
#include "../libgnomeprint/modules/cups/gnome-print-cups-transport.c"

static void
test_cups_model_xml_and_escaping (void)
{
	CupsModelInfo *info;
	CupsMediaEntry *m1, *m2;
	CupsSourceEntry *s1, *s2, *s3;
	GPAModel *model;
	GPANode *media_list;
	GPANode *source_list;
	GPANode *duplex;
	GPANode *tumble;
	GPANode *child;
	guchar *val;

	info = g_new0 (CupsModelInfo, 1);
	info->model_id = g_strdup ("CUPS-Test-Escaping");
	info->display_name = g_strdup ("Printer & <\"Test\"> '1'");
	info->media = g_ptr_array_new_with_free_func (cups_media_entry_free);
	info->sources = g_ptr_array_new_with_free_func (cups_source_entry_free);
	info->has_duplex = TRUE;
	info->default_duplex = TRUE;
	info->default_tumble = FALSE;
	info->default_media = g_strdup ("A4");
	info->default_source = g_strdup ("Tray1");

	m1 = g_new0 (CupsMediaEntry, 1);
	m1->id = g_strdup ("USLetter");
	m1->name = g_strdup ("US Letter <8.5\" x 11\">");
	m1->width_pt = 612;
	m1->length_pt = 792;
	g_ptr_array_add (info->media, m1);

	m2 = g_new0 (CupsMediaEntry, 1);
	m2->id = g_strdup ("A4");
	m2->name = g_strdup ("A4 & ISO");
	m2->width_pt = 595;
	m2->length_pt = 842;
	g_ptr_array_add (info->media, m2);

	s1 = g_new0 (CupsSourceEntry, 1);
	s1->id = g_strdup ("auto");
	s1->name = g_strdup ("Auto");
	g_ptr_array_add (info->sources, s1);

	s2 = g_new0 (CupsSourceEntry, 1);
	s2->id = g_strdup ("Tray1");
	s2->name = g_strdup ("Tray 1");
	g_ptr_array_add (info->sources, s2);

	s3 = g_new0 (CupsSourceEntry, 1);
	s3->id = g_strdup ("Manual");
	s3->name = g_strdup ("Bypass & <Manual>");
	g_ptr_array_add (info->sources, s3);

	model = get_model_from_info (info);
	g_assert_nonnull (model);
	g_assert_true (gpa_node_verify (GPA_NODE (model)));

	media_list = gpa_node_get_child_from_path (GPA_NODE (model), (const guchar *) "Options.Output.Media.PhysicalSize");
	g_assert_nonnull (media_list);
	child = gpa_node_get_child_from_path (media_list, (const guchar *) "USLetter");
	g_assert_nonnull (child);
	gpa_node_unref (child);
	child = gpa_node_get_child_from_path (media_list, (const guchar *) "A4");
	g_assert_nonnull (child);
	gpa_node_unref (child);
	gpa_node_unref (media_list);

	source_list = gpa_node_get_child_from_path (GPA_NODE (model), (const guchar *) "Options.Output.PaperSource");
	g_assert_nonnull (source_list);
	child = gpa_node_get_child_from_path (source_list, (const guchar *) "Tray1");
	g_assert_nonnull (child);
	gpa_node_unref (child);
	gpa_node_unref (source_list);

	duplex = gpa_node_get_child_from_path (GPA_NODE (model), (const guchar *) "Options.Output.Job.Duplex");
	g_assert_nonnull (duplex);
	val = gpa_node_get_value (duplex);
	g_assert_cmpstr ((const char *) val, ==, "true");
	g_free (val);
	gpa_node_unref (duplex);

	tumble = gpa_node_get_child_from_path (GPA_NODE (model), (const guchar *) "Options.Output.Job.Tumble");
	g_assert_nonnull (tumble);
	val = gpa_node_get_value (tumble);
	g_assert_cmpstr ((const char *) val, ==, "false");
	g_free (val);
	gpa_node_unref (tumble);

	gpa_node_unref (GPA_NODE (model));
	cups_model_info_free (info);
}

static void
test_cups_helpers (void)
{
	gboolean duplex = FALSE, tumble = FALSE;

	/* 215.9 mm = 21590 hundredths of mm = 612 pt (US Letter width) */
	g_assert_cmpint (cups_hundredths_mm_to_points (21590), ==, 612);
	/* 279.4 mm = 27940 hundredths of mm = 792 pt (US Letter height) */
	g_assert_cmpint (cups_hundredths_mm_to_points (27940), ==, 792);
	g_assert_cmpint (cups_hundredths_mm_to_points (0), ==, 0);

	g_assert_cmpstr (cups_state_name_from_option ("3"), ==, _("Ready"));
	g_assert_cmpstr (cups_state_name_from_option ("4"), ==, _("Printing"));
	g_assert_cmpstr (cups_state_name_from_option ("5"), ==, _("Paused"));
	g_assert_cmpstr (cups_state_name_from_option ("99"), ==, _("Unknown"));

	cups_parse_sides_value (CUPS_SIDES_ONE_SIDED, &duplex, &tumble);
	g_assert_false (duplex);
	g_assert_false (tumble);

	cups_parse_sides_value (CUPS_SIDES_TWO_SIDED_PORTRAIT, &duplex, &tumble);
	g_assert_true (duplex);
	g_assert_false (tumble);

	cups_parse_sides_value (CUPS_SIDES_TWO_SIDED_LANDSCAPE, &duplex, &tumble);
	g_assert_true (duplex);
	g_assert_true (tumble);
}

static void
test_cups_module_load (void)
{
	const gchar *modules_dir = g_getenv ("GNOME_PRINT_MODULES_DIR");
	gchar *path;
	GModule *mod;
	gpointer sym = NULL;
	GpaModuleInfo info;
	gboolean (*init_fn) (GpaModuleInfo *);
	GPAList *list;

	g_assert_nonnull (modules_dir);
	path = g_build_filename (modules_dir, "libgnomeprintcups." G_MODULE_SUFFIX, NULL);
	mod = g_module_open (path, G_MODULE_BIND_LAZY);
	g_assert_nonnull (mod);

	g_assert_true (g_module_symbol (mod, "gpa_module_init", &sym));
	g_assert_nonnull (sym);
	init_fn = (gboolean (*) (GpaModuleInfo *)) sym;
	memset (&info, 0, sizeof (info));
	g_assert_true (init_fn (&info));
	g_assert_nonnull (info.printer_list_append);

	/* With CUPS_SERVER=/nonexistent, appending printers must succeed cleanly with 0 printers */
	list = gpa_list_new (GPA_TYPE_PRINTER, "TestPrinters", TRUE);
	info.printer_list_append (list, path);
	gpa_node_unref (GPA_NODE (list));

	g_assert_true (g_module_symbol (mod, "gnome_print__transport_get_type", &sym));
	g_assert_nonnull (sym);

	g_module_close (mod);
	g_free (path);
}

static void
test_cups_transport_write (void)
{
	GPTransportCups *tc;
	gchar *tmp_path = NULL;
	gchar *contents = NULL;
	gsize len = 0;
	gint fd;
	gint ret;
	const guchar payload[] = "Hello CUPS transport\n";

	/* 1. Writing to a valid temporary file succeeds and writes all bytes */
	fd = g_file_open_tmp ("lgp-cups-XXXXXX.ps", &tmp_path, NULL);
	g_assert_cmpint (fd, >=, 0);

	tc = GP_TRANSPORT_CUPS (g_object_new (GP_TYPE_TRANSPORT_CUPS, NULL));
	tc->file = fdopen (fd, "wb");
	g_assert_nonnull (tc->file);

	ret = gp_transport_cups_write (GNOME_PRINT_TRANSPORT (tc), payload, (gint) strlen ((const char *) payload));
	g_assert_cmpint (ret, ==, (gint) strlen ((const char *) payload));
	fclose (tc->file);
	tc->file = NULL;
	g_object_unref (tc);

	g_assert_true (g_file_get_contents (tmp_path, &contents, &len, NULL));
	g_assert_cmpuint (len, ==, strlen ((const char *) payload));
	g_assert_cmpmem (contents, len, payload, len);
	g_free (contents);
	g_unlink (tmp_path);
	g_free (tmp_path);

	/* 2. Writing to a read-only FILE* fails cleanly instead of looping forever */
	tc = GP_TRANSPORT_CUPS (g_object_new (GP_TYPE_TRANSPORT_CUPS, NULL));
	tc->file = fopen ("/dev/null", "r");
	g_assert_nonnull (tc->file);

	g_test_expect_message ("GnomePrintCupsTest", G_LOG_LEVEL_WARNING, "*Writing output file failed*");
	ret = gp_transport_cups_write (GNOME_PRINT_TRANSPORT (tc), payload, (gint) strlen ((const char *) payload));
	g_test_assert_expected_messages ();
	g_assert_cmpint (ret, ==, GNOME_PRINT_ERROR_UNKNOWN);
	fclose (tc->file);
	tc->file = NULL;
	g_object_unref (tc);
}

int
main (int argc, char **argv)
{
	GnomePrintConfig *cfg;

	g_test_init (&argc, &argv, NULL);

	cfg = gnome_print_config_default ();
	g_assert_nonnull (cfg);
	gnome_print_config_unref (cfg);

	g_test_add_func ("/cups/model_xml_and_escaping", test_cups_model_xml_and_escaping);
	g_test_add_func ("/cups/helpers", test_cups_helpers);
	g_test_add_func ("/cups/module_load", test_cups_module_load);
	g_test_add_func ("/cups/transport_write", test_cups_transport_write);

	return g_test_run ();
}
