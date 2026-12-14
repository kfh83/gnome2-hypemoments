#include "in-terminal.h"

static TerminalProfile *
create_profile (const char *name)
{
	GtkWidget *dialog;

	choose_menu_item (first_window (), "New _Profile...", NULL);
	WAIT_FOR (dialog = find_dialog ("New Profile"));
	gtk_entry_set_text (GTK_ENTRY (find_glade_widget (dialog, "new-profile-name-entry")), name);
	gtk_button_clicked (GTK_BUTTON (find_glade_widget (dialog, "new-profile-create-button")));
	WAIT_FOR (terminal_profile_lookup_by_visible_name (name));
	run_main_loop (300);

	return terminal_profile_lookup_by_visible_name (name);
}

static void
test_create (void)
{
	TerminalProfile *first = terminal_screen_get_profile (first_screen ());
	TerminalProfile *second, *third;

	terminal_profile_set_exit_action (first, TERMINAL_EXIT_RESTART);
	terminal_profile_set_use_skey (first, FALSE);
	WAIT_FOR (terminal_profile_get_exit_action (first) == TERMINAL_EXIT_RESTART && !terminal_profile_get_use_skey (first));

	second = create_profile ("Second");
	g_assert_cmpint (terminal_profile_get_count (), ==, 2);
	g_assert_true (terminal_profile_lookup (FALLBACK_PROFILE_ID) == first);
	g_assert_false (terminal_profile_get_forgotten (first));
	g_assert_cmpint (terminal_profile_get_exit_action (second), ==, TERMINAL_EXIT_RESTART);
	g_assert_false (terminal_profile_get_use_skey (second));

	/* The ids of these two would be the same without a suffix. */
	third = create_profile ("Second/");
	g_assert_true (third != second);
	g_assert_cmpint (terminal_profile_get_count (), ==, 3);
	g_assert_false (terminal_profile_get_forgotten (second));
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	load_schemas ();

	ADD_TEST ("/profiles/create", test_create, "--disable-factory");

	return g_test_run ();
}
