#include <string.h>
#include <gmodule.h>
#include <libbonobo.h>
#include <libgnome/libgnome.h>
#include <libgnome/libgnometypebuiltins.h>

static GnomeProgram *program;

static void
test_identity (void)
{
	g_autofree char *speaker = NULL;

	g_assert_true (gnome_program_get () == program);
	g_assert_cmpstr (gnome_program_get_app_id (program), ==, "test-program");
	g_assert_cmpstr (gnome_program_get_app_version (program), ==, "1.5");
	g_assert_cmpstr (gnome_program_get_human_readable_name (program), ==, "Test Program");

	/* The command line named the sound server. */
	g_object_get (program, GNOME_PARAM_ESPEAKER, &speaker, NULL);
	g_assert_cmpstr (speaker, ==, "host:1");
}

/* GNOME_MODULES names the module by its short name, after one that the command line names too. */
static void
test_loaded_module (void)
{
	GModule *library = g_module_open ("libtest-libgnome-module.so", G_MODULE_BIND_LAZY);
	gpointer info;

	g_assert_nonnull (library);
	g_assert_true (g_module_symbol (library, "dynamic_module_info", &info));
	g_assert_true (gnome_program_module_registered (info));
	g_module_close (library);
}

static void
test_locate_file (void)
{
	g_autofree char *absolute = gnome_program_locate_file (NULL, GNOME_FILE_DOMAIN_APP_DATADIR, "/etc/passwd", TRUE, NULL);
	g_autofree char *pixmap = gnome_program_locate_file (NULL, GNOME_FILE_DOMAIN_PIXMAP, "a.png", FALSE, NULL);
	GSList *places = NULL;

	g_assert_cmpstr (absolute, ==, "/etc/passwd");
	g_assert_cmpstr (pixmap, ==, "/first/pixmaps/a.png");

	gnome_program_locate_file (NULL, GNOME_FILE_DOMAIN_PIXMAP, "a.png", FALSE, &places);
	g_assert_cmpuint (g_slist_length (places), ==, 2);
	g_assert_cmpstr (places->next->data, ==, "/second/share/pixmaps/a.png");
	g_slist_free_full (places, g_free);
}

static void
test_enum_types (void)
{
	GEnumClass *domains = g_type_class_ref (GNOME_TYPE_FILE_DOMAIN);

	g_assert_cmpstr (g_enum_get_value (domains, GNOME_FILE_DOMAIN_APP_HELP)->value_nick, ==, "app-help");
	g_type_class_unref (domains);
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void
test_second_program (void)
{
	char *argv[] = { "second", NULL };
	GParameter parameter = { GNOME_PARAM_HUMAN_READABLE_NAME, G_VALUE_INIT };
	GnomeProgram *second;

	g_value_init (&parameter.value, G_TYPE_STRING);
	g_value_set_string (&parameter.value, "Second");
	second = gnome_program_init_paramv (GNOME_TYPE_PROGRAM, "second", "2", LIBGNOME_MODULE, 1, argv, 1, &parameter);
	g_value_unset (&parameter.value);

	g_assert_cmpstr (gnome_program_get_human_readable_name (second), ==, "Second");
	g_assert_true (gnome_program_get () == program);
	g_object_unref (second);
}
G_GNUC_END_IGNORE_DEPRECATIONS

int
main (int argc, char **argv)
{
	char *arguments[] = { "test-program", "--espeaker=host:1", "--load-modules=missing", NULL };
	int result;

	g_test_init (&argc, &argv, NULL);
	g_setenv ("GNOME_MODULES", "missing,test-libgnome-module", TRUE);
	program = gnome_program_init ("test-program", "1.5", LIBGNOME_MODULE, 3, arguments,
				      GNOME_PARAM_HUMAN_READABLE_NAME, "Test Program",
				      GNOME_PARAM_GNOME_DATADIR, "/first",
				      GNOME_PARAM_GNOME_PATH, "/second",
				      NULL);
	/* Reading --load-modules left the option tables alone. */
	g_assert_null (libgnome_module_info_get ()->options[0].longName);

	g_test_add_func ("/program/identity", test_identity);
	g_test_add_func ("/program/loaded-module", test_loaded_module);
	g_test_add_func ("/program/locate-file", test_locate_file);
	g_test_add_func ("/program/enum-types", test_enum_types);
	g_test_add_func ("/program/second-program", test_second_program);
	result = g_test_run ();

	g_object_unref (program);
	g_assert_cmpint (bonobo_debug_shutdown (), ==, 0);
	return result;
}
