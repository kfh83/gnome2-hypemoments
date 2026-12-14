#include <glib/gstdio.h>
#include <libbonobo.h>
#include <libgnome/libgnome.h>

static void
make_document (const char *doc_id, const char *name)
{
	g_autofree char *folder = g_build_filename (g_getenv ("HOME"), "share/gnome/help", doc_id, "C", NULL);
	g_autofree char *path = g_build_filename (folder, name, NULL);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_true (g_file_set_contents (path, "", 0, NULL));
}

/* No program shows help here, so a document that was found ends in an error about that. */
static void
check_found (gboolean shown, GError *error)
{
	g_assert_false (shown);
	g_assert_error (error, GNOME_URL_ERROR, GNOME_URL_ERROR_NO_DEFAULT);
	g_error_free (error);
}

static void
test_application (void)
{
	GError *error = NULL;

	make_document ("test-help", "manual.xml");
	check_found (gnome_help_display ("manual", "section", &error), error);
}

static void
test_other_document (void)
{
	GError *error = NULL;

	make_document ("other", "guide.xml");
	check_found (gnome_help_display_with_doc_id (NULL, "other", "guide.xml", NULL, &error), error);
	error = NULL;
	check_found (gnome_help_display_desktop (NULL, "other", "guide", NULL, &error), error);
}

static void
test_missing (void)
{
	g_autoptr (GError) error = NULL;

	g_assert_false (gnome_help_display_with_doc_id (NULL, "missing", "guide", NULL, &error));
	g_assert_error (error, GNOME_HELP_ERROR, GNOME_HELP_ERROR_NOT_FOUND);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program;
	g_autofree char *share = g_build_filename (g_getenv ("HOME"), "share", NULL);
	int result;

	g_test_init (&argc, &argv, NULL);
	program = gnome_program_init ("test-help", "1", LIBGNOME_MODULE, argc, argv,
				      GNOME_PARAM_GNOME_DATADIR, share,
				      GNOME_PARAM_APP_DATADIR, share,
				      NULL);

	g_test_add_func ("/help/application", test_application);
	g_test_add_func ("/help/other-document", test_other_document);
	g_test_add_func ("/help/missing", test_missing);
	result = g_test_run ();

	g_object_unref (program);
	g_assert_cmpint (bonobo_debug_shutdown (), ==, 0);
	return result;
}
