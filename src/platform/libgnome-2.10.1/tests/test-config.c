#include <string.h>
#include <glib/gstdio.h>
#include <libbonobo.h>
#include <libgnome/libgnome.h>

static void
write_file (const char *name, const char *text)
{
	g_autofree char *path = g_build_filename (gnome_user_dir_get (), name, NULL);

	g_assert_true (g_file_set_contents (path, text, -1, NULL));
}

/* Values come back after they were written to the file and read again. */
static void
test_values (void)
{
	const char *const names[] = { "plain", "with space", "back\\slash", "ends\\", "last" };
	g_autofree char *text = NULL;
	g_auto (GStrv) vector = NULL;
	gboolean used_default;
	int i, count;

	gnome_config_set_int ("/values/numbers/int", -42);
	gnome_config_set_float ("/values/numbers/float", 0.1);
	gnome_config_set_bool ("/values/numbers/bool", TRUE);
	gnome_config_set_string ("/values/text/string", "one\ntwo\\three\r");
	gnome_config_set_vector ("/values/text/vector", G_N_ELEMENTS (names), names);
	g_assert_true (gnome_config_sync ());

	g_assert_cmpint (gnome_config_get_int ("/values/numbers/int"), ==, -42);
	g_assert_cmpfloat (gnome_config_get_float ("/values/numbers/float"), ==, 0.1);
	g_assert_true (gnome_config_get_bool ("/values/numbers/bool"));
	text = gnome_config_get_string ("/values/text/string");
	g_assert_cmpstr (text, ==, "one\ntwo\\three\r");

	gnome_config_get_vector ("/values/text/vector", &count, &vector);
	g_assert_cmpint (count, ==, G_N_ELEMENTS (names));
	for (i = 0; i < count; i++)
		g_assert_cmpstr (vector[i], ==, names[i]);

	g_assert_cmpint (gnome_config_get_int_with_default ("/values/numbers/none=7", &used_default), ==, 7);
	g_assert_true (used_default);
}

/* The path is split the way the manual describes it. */
static void
test_paths (void)
{
	g_autofree char *file = g_build_filename (gnome_user_dir_get (), "absolute", NULL);
	g_autofree char *key = g_strdup_printf ("=%s=section/key", file);
	g_autofree char *key_default = g_strdup_printf ("=%s=section/other=5", file);

	gnome_config_set_int (key, 3);
	g_assert_true (gnome_config_sync ());
	g_assert_cmpint (gnome_config_get_int (key), ==, 3);
	g_assert_cmpint (gnome_config_get_int (key_default), ==, 5);

	gnome_config_set_int ("/folder/deep/file/section/key", 4);
	g_assert_true (gnome_config_sync ());
	gnome_config_push_prefix ("/folder/deep/file/section/");
	g_assert_cmpint (gnome_config_get_int ("key"), ==, 4);
	gnome_config_pop_prefix ();
}

static void
test_file_name_case (void)
{
	gnome_config_set_int ("/Case/section/key", 1);
	gnome_config_set_int ("/case/section/key", 2);
	g_assert_cmpint (gnome_config_get_int ("/Case/section/key"), ==, 1);
	g_assert_cmpint (gnome_config_get_int ("/case/section/key"), ==, 2);
}

static void
test_cut_off_header (void)
{
	write_file ("cut-off", "[whole]\nkey=1\n[cut");
	g_assert_cmpint (gnome_config_get_int ("/cut-off/whole/key"), ==, 1);
	g_assert_false (gnome_config_has_section ("/cut-off/cut"));
}

static void
test_removed_entries (void)
{
	g_autofree char *name = NULL;
	void *iterator;

	write_file ("removed", "[kept]\na=1\nb=2\n[gone]\nc=3\n");
	gnome_config_clean_key ("/removed/kept/b");
	gnome_config_clean_section ("/removed/gone");

	iterator = gnome_config_init_iterator_sections ("/removed");
	iterator = gnome_config_iterator_next (iterator, &name, NULL);
	g_assert_cmpstr (name, ==, "kept");
	g_assert_null (gnome_config_iterator_next (iterator, NULL, NULL));
	g_clear_pointer (&name, g_free);

	iterator = gnome_config_init_iterator ("/removed/kept");
	iterator = gnome_config_iterator_next (iterator, &name, NULL);
	g_assert_cmpstr (name, ==, "a");
	g_assert_null (gnome_config_iterator_next (iterator, NULL, NULL));
}

/* Writing a private file leaves the unsaved changes of the public one with the same name. */
static void
test_private_sync (void)
{
	gnome_config_set_int ("/same/section/key", 1);
	gnome_config_private_set_int ("/same/section/key", 2);
	g_assert_true (gnome_config_private_sync_file ("/same"));
	g_assert_cmpint (gnome_config_get_int ("/same/section/key"), ==, 1);
	g_assert_cmpint (gnome_config_private_get_int ("/same/section/key"), ==, 2);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program;
	g_autofree char *user_dir = g_build_filename (g_getenv ("HOME"), "elsewhere", NULL);
	int result;

	g_test_init (&argc, &argv, NULL);
	g_setenv ("GNOME22_USER_DIR", user_dir, TRUE);
	program = gnome_program_init ("test-config", "1", LIBGNOME_MODULE, argc, argv, NULL);

	g_test_add_func ("/config/values", test_values);
	g_test_add_func ("/config/paths", test_paths);
	g_test_add_func ("/config/file-name-case", test_file_name_case);
	g_test_add_func ("/config/cut-off-header", test_cut_off_header);
	g_test_add_func ("/config/removed-entries", test_removed_entries);
	g_test_add_func ("/config/private-sync", test_private_sync);
	result = g_test_run ();

	gnome_config_drop_all ();
	g_object_unref (program);
	g_assert_cmpint (bonobo_debug_shutdown (), ==, 0);
	return result;
}
