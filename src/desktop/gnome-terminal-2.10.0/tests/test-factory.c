#include "in-terminal.h"
#include <glib/gstdio.h>

/* Starts the installed kind of terminal, which hands its arguments to this one. */
static void
run_terminal (const char *folder, const char *arguments)
{
	g_autofree char *line = g_strconcat (g_getenv ("TEST_TERMINAL"), " ", arguments, NULL);
	g_auto (GStrv) argv = NULL;
	g_autoptr (GError) error = NULL;

	g_assert_true (g_shell_parse_argv (line, NULL, &argv, &error));
	g_assert_true (g_spawn_async (folder, argv, NULL, 0, NULL, NULL, NULL, &error));
	g_assert_no_error (error);
}

static TerminalWindow *
wait_for_window (guint number)
{
	g_autoptr (GList) windows = NULL;

	WAIT_FOR (count_windows () == number);
	windows = terminal_windows ();

	return g_list_nth_data (windows, number - 1);
}

static const char *
folder_of (TerminalWindow *window)
{
	return terminal_screen_get_working_dir (terminal_window_get_active (window));
}

static void
test_folders (void)
{
	run_terminal ("/usr", "");
	g_assert_cmpstr (folder_of (wait_for_window (2)), ==, "/usr");
	run_terminal ("/usr", "--working-directory=share");
	g_assert_cmpstr (folder_of (wait_for_window (3)), ==, "/usr/share");
	run_terminal ("/usr", "--default-working-directory=/var");
	g_assert_cmpstr (folder_of (wait_for_window (4)), ==, "/var");
}

static void
test_options (void)
{
	TerminalWindow *window;

	run_terminal ("/", "--role=special");
	window = wait_for_window (2);
	g_assert_cmpstr (gtk_window_get_role (GTK_WINDOW (window)), ==, "special");

	run_terminal ("/", "--startup-id=given_TIME5");
	wait_for_window (3);

	run_terminal ("/", g_strdup_printf ("--display=%s --title=other", g_getenv ("DISPLAY")));
	window = wait_for_window (4);
	g_assert_true (gtk_widget_get_display (GTK_WIDGET (window)) == gdk_display_get_default ());

	run_terminal ("/", "--full-screen --window --window");
	WAIT_FOR (count_windows () >= 6);
	run_main_loop (300);
	{
		g_autoptr (GList) windows = terminal_windows ();
		gint full = 0;

		for (GList *item = windows; item; item = item->next)
			full += terminal_window_get_fullscreen (item->data);
		g_assert_cmpint (full, ==, 1);
	}
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	load_schemas ();

	ADD_TEST ("/factory/folders", test_folders, "");
	ADD_TEST ("/factory/options", test_options, "");

	return g_test_run ();
}
