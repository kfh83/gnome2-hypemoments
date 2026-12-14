#include "in-terminal.h"
#include <glib/gstdio.h>
#include <libgnomeui/libgnomeui.h>
#include <signal.h>
#include <string.h>

#define WORDS "two words\nit's\n$HOME\nend\n"

/* The command that the session manager would start at the next login. */
static char **
saved_command (void)
{
	GnomeClient *client = gnome_master_client ();
	gboolean handled = FALSE;

	g_signal_emit_by_name (client, "save_yourself", 0, GNOME_SAVE_BOTH, FALSE, GNOME_INTERACT_NONE, FALSE, &handled);
	g_assert_true (handled);
	g_assert_nonnull (client->restart_command);

	return g_strdupv (client->restart_command);
}

static guint
count_arguments (char **command, const char *start)
{
	guint count = 0;

	for (; *command; command++)
		count += g_str_has_prefix (*command, start);

	return count;
}

static void
test_restore (void)
{
	g_autofree char *path = g_build_filename (g_get_home_dir (), "words", NULL);
	g_autofree char *before = NULL, *after = NULL;
	g_auto (GStrv) command = NULL;
	g_autoptr (GError) error = NULL;
	GPid restored;

	WAIT_FOR ((g_free (before), before = home_file ("words")) && strstr (before, "end"));
	g_assert_cmpstr (before, ==, WORDS);

	command = saved_command ();
	g_assert_cmpuint (count_arguments (command, "--window-with-profile-internal-id="), ==, 3);
	g_assert_cmpuint (count_arguments (command, "--tab-with-profile-internal-id="), ==, 1);
	g_assert_cmpuint (count_arguments (command, "--geometry"), ==, 3);
	g_assert_cmpuint (count_arguments (command, "--zoom"), ==, 1);
	g_assert_cmpuint (count_arguments (command, "--command"), ==, 1);

	/* The restored terminal starts the same programs with the same arguments. */
	g_assert_cmpint (g_unlink (path), ==, 0);
	g_free (command[0]);
	command[0] = g_strdup (g_getenv ("TEST_TERMINAL"));
	g_assert_true (g_spawn_async (NULL, command, NULL, G_SPAWN_DO_NOT_REAP_CHILD, NULL, NULL, &restored, &error));
	g_assert_no_error (error);
	WAIT_FOR ((g_free (after), after = home_file ("words")) && strstr (after, "end"));
	g_assert_cmpint (kill (restored, SIGTERM), ==, 0);
	g_assert_cmpstr (after, ==, WORDS);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	load_schemas ();

	ADD_TEST ("/session/restore", test_restore,
	          "--disable-factory --window --zoom=1.2 --window --tab --window "
	          "-x sh -c 'printf \"%s\\n\" \"$@\" end > ~/words; sleep 5' sh 'two words' \"it's\" '$HOME'");

	return g_test_run ();
}
