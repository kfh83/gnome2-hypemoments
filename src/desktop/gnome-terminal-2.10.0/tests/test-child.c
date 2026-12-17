#include "in-terminal.h"
#include <gdk/gdkx.h>
#include <string.h>

static void
test_environment (void)
{
	g_autofree char *text = NULL;
	g_auto (GStrv) lines = NULL;
	g_autofree char *window = g_strdup_printf ("%lu", GDK_WINDOW_XID (gtk_widget_get_window (terminal_screen_get_widget (first_screen ()))));

	WAIT_FOR ((g_free (text), text = home_file ("environment")) && strstr (text, "end"));
	lines = g_strsplit (text, "\n", -1);
	g_assert_cmpuint (g_strv_length (lines), >=, 5);
	g_assert_cmpstr (lines[0], ==, "/usr/share");
	g_assert_cmpstr (lines[1], ==, "truecolor");
	g_assert_cmpstr (lines[2], ==, "xterm-256color");
	g_assert_cmpstr (lines[3], ==, window);
}

static void
test_shell (void)
{
	const char command[] = "echo $((6 * 7))-$0\n";

	terminal_widget_write_data_to_child (terminal_screen_get_widget (first_screen ()), command, strlen (command));
	WAIT_FOR (screen_has ("42-/bin/sh") || screen_has ("42-sh"));
}

static void
test_tabs (void)
{
	choose_menu_item (first_window (), "Open Ta_b", "Default");
	WAIT_FOR (terminal_window_get_screen_count (first_window ()) == 2);
	run_main_loop (200);
	choose_menu_item (first_window (), "C_lose Tab", NULL);
	WAIT_FOR (terminal_window_get_screen_count (first_window ()) == 1);
	run_main_loop (200);
	test_shell ();
}

static void
test_missing_command (void)
{
	WAIT_FOR (find_dialog (""));
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	load_schemas ();

	ADD_TEST ("/child/environment", test_environment,
	          "--disable-factory --working-directory=/usr/share -x sh -c "
	          "'printf \"%s\\n\" \"$PWD\" \"$COLORTERM\" \"$TERM\" \"$WINDOWID\" end > ~/environment; sleep 60'");
	ADD_TEST ("/child/shell", test_shell, "--disable-factory");
	ADD_TEST ("/child/tabs", test_tabs, "--disable-factory");
	ADD_TEST ("/child/missing-command", test_missing_command, "--disable-factory -x /nonexistent/program");

	return g_test_run ();
}
