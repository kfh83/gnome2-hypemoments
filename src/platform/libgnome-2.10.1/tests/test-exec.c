#include <errno.h>
#include <string.h>
#include <gconf/gconf-client.h>
#include <glib/gstdio.h>
#include <libbonobo.h>
#include <libgnome/libgnome.h>

/* The program isn't a child of this process, so its file is all there is to wait for. */
static char *
wait_for_file (const char *path)
{
	char *text;
	int i;

	for (i = 0; i < 1000; i++) {
		if (g_file_get_contents (path, &text, NULL, NULL)) {
			if (g_str_has_suffix (text, "\n"))
				return text;
			g_free (text);
		}
		g_usleep (10000);
	}
	g_assert_not_reached ();
}

static void
test_environment (void)
{
	const char *folder = g_getenv ("HOME");
	g_autofree char *path = g_build_filename (folder, "output", NULL);
	g_autofree char *text = NULL;
	char *argv[] = { "sh", "-c", "echo \"$PWD $ADDED\" > output", NULL };
	char *envv[] = { "ADDED=value", NULL };
	g_autofree char *expected = g_strdup_printf ("%s value\n", folder);

	g_assert_cmpint (gnome_execute_async_with_env (folder, 3, argv, 1, envv), >, 0);
	text = wait_for_file (path);
	g_assert_cmpstr (text, ==, expected);
}

static void
test_shell (void)
{
	g_autofree char *path = g_build_filename (g_getenv ("HOME"), "shell", NULL);
	g_autofree char *text = NULL;

	g_assert_cmpint (gnome_execute_shell (g_getenv ("HOME"), "echo done > shell"), >, 0);
	text = wait_for_file (path);
	g_assert_cmpstr (text, ==, "done\n");
}

static void
test_missing_program (void)
{
	char *argv[] = { "/nonexistent/program", NULL };
	int pid, error;

	g_test_expect_message ("Gnome", G_LOG_LEVEL_MESSAGE, "*returning -1");
	pid = gnome_execute_async (NULL, 1, argv);
	error = errno;
	g_test_assert_expected_messages ();
	g_assert_cmpint (pid, ==, -1);
	g_assert_cmpint (error, ==, ENOENT);
}

static void
test_terminal (void)
{
	GConfClient *client = gconf_client_get_default ();
	char **argv = g_new0 (char *, 2);
	int argc = -1;

	argv[0] = g_strdup ("program");
	gconf_client_set_string (client, "/desktop/gnome/applications/terminal/exec", "some-terminal", NULL);
	gconf_client_set_string (client, "/desktop/gnome/applications/terminal/exec_arg", "-x", NULL);
	gnome_prepend_terminal_to_vector (&argc, &argv);

	g_assert_cmpint (argc, ==, 3);
	g_assert_cmpstr (argv[0], ==, "some-terminal");
	g_assert_cmpstr (argv[1], ==, "-x");
	g_assert_cmpstr (argv[2], ==, "program");
	g_assert_null (argv[3]);

	g_strfreev (argv);
	g_object_unref (client);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program;
	int result;

	g_test_init (&argc, &argv, NULL);
	program = gnome_program_init ("test-exec", "1", LIBGNOME_MODULE, argc, argv, NULL);

	g_test_add_func ("/exec/environment", test_environment);
	g_test_add_func ("/exec/shell", test_shell);
	g_test_add_func ("/exec/missing-program", test_missing_program);
	g_test_add_func ("/exec/terminal", test_terminal);
	result = g_test_run ();

	g_object_unref (program);
	g_assert_cmpint (bonobo_debug_shutdown (), ==, 0);
	return result;
}
