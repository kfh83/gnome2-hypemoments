#include "in-terminal.h"

static gboolean
setting (const char *name)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *key = g_strconcat (CONF_GLOBAL_PREFIX "/", name, NULL);
	gboolean value = gconf_client_get_bool (client, key, NULL);

	g_object_unref (client);

	return value;
}

static void
test_shortcuts (void)
{
	GtkWidget *dialog, *mnemonics, *menu_key;

	choose_menu_item (first_window (), "_Keyboard Shortcuts...", NULL);
	WAIT_FOR (dialog = find_dialog ("Keyboard Shortcuts"));
	mnemonics = find_glade_widget (dialog, "disable-mnemonics-checkbutton");
	menu_key = find_glade_widget (dialog, "disable-menu-accel-checkbutton");
	g_assert_false (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (mnemonics)));
	g_assert_false (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (menu_key)));

	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (mnemonics), TRUE);
	WAIT_FOR (!setting ("use_mnemonics"));
	run_main_loop (200);
	g_assert_true (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (mnemonics)));
	g_assert_false (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (menu_key)));
	g_assert_true (setting ("use_menu_accelerators"));

	/* Settings still change after the dialog is gone. */
	gtk_widget_destroy (dialog);
	gconf_client_set_bool (gconf_client_get_default (), CONF_GLOBAL_PREFIX "/use_menu_accelerators", FALSE, NULL);
	gconf_client_set_bool (gconf_client_get_default (), CONF_GLOBAL_PREFIX "/use_mnemonics", TRUE, NULL);
	run_main_loop (300);
}

static void
test_others (void)
{
	GtkWidget *dialog;

	choose_menu_item (first_window (), "C_urrent Profile...", NULL);
	WAIT_FOR (dialog = find_dialog ("Editing Profile \"Default\""));
	run_main_loop (200);
	gtk_widget_destroy (dialog);
	choose_menu_item (first_window (), "P_rofiles...", NULL);
	WAIT_FOR (dialog = find_dialog ("Profiles"));
	gtk_widget_destroy (dialog);
	choose_menu_item (first_window (), "_Set Title...", NULL);
	WAIT_FOR (dialog = find_dialog ("Set Title"));
	gtk_widget_destroy (dialog);
	choose_menu_item (first_window (), "_Add or Remove...", NULL);
	WAIT_FOR (dialog = find_dialog ("Add or Remove Terminal Encodings"));
	gtk_widget_destroy (dialog);
	run_main_loop (200);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	load_schemas ();

	ADD_TEST ("/dialogs/shortcuts", test_shortcuts, "--disable-factory");
	ADD_TEST ("/dialogs/others", test_others, "--disable-factory");

	return g_test_run ();
}
