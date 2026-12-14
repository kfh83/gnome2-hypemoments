/* The dialogs of a running panel */
#include <glib/gstdio.h>
#include <gdk/gdkkeysyms.h>
#include "panel-properties-dialog.h"
#include "panel-run-dialog.h"
#include "session.h"

/* Types at the end of the entry, as the keyboard does. */
static void
type (GtkWidget *entry, const char *text)
{
	for (const char *p = text; *p; p = g_utf8_next_char (p)) {
		gunichar character = g_utf8_get_char (p);
		char string[7] = "";
		GdkEvent *event = gdk_event_new (GDK_KEY_PRESS);

		event->key.window = g_object_ref (entry->window);
		event->key.keyval = gdk_unicode_to_keyval (character);
		event->key.length = g_unichar_to_utf8 (character, string);
		event->key.string = g_strdup (string);
		if (!gtk_widget_event (entry, event)) {
			int position = gtk_editable_get_position (GTK_EDITABLE (entry));

			gtk_editable_insert_text (GTK_EDITABLE (entry), string, -1, &position);
			gtk_editable_set_position (GTK_EDITABLE (entry), position);
		}
		gdk_event_free (event);
	}
}

static void
check_entry (GtkWidget *entry, const char *text, int start, int end)
{
	int selected_from = -1, selected_to = -1;

	g_assert_cmpstr (gtk_entry_get_text (GTK_ENTRY (entry)), ==, text);
	gtk_editable_get_selection_bounds (GTK_EDITABLE (entry), &selected_from, &selected_to);
	g_assert_cmpint (selected_from, ==, start);
	g_assert_cmpint (selected_to, ==, end);
}

static GtkWidget *
show_run_dialog (GtkWidget **entry)
{
	GtkWidget *dialog;

	panel_run_dialog_present (gdk_screen_get_default (), GDK_CURRENT_TIME);
	dialog = session_find_window ("Run Application");
	g_assert_nonnull (dialog);
	*entry = session_find_widget (dialog, GTK_TYPE_ENTRY, NULL);
	g_assert_nonnull (*entry);
	return dialog;
}

/* The rest of the name is added and selected, so that typing on replaces it. */
static void
test_completion (void)
{
	GtkWidget *entry, *dialog = show_run_dialog (&entry);

	type (entry, "caf\303\251 f");
	check_entry (entry, "caf\303\251 folder/", 6, 12);
	type (entry, "i");
	check_entry (entry, "caf\303\251 fi", 7, 7);
	gtk_widget_destroy (dialog);
}

static void
test_run (void)
{
	GtkWidget *entry, *dialog = show_run_dialog (&entry);
	g_autofree char *made = g_build_filename (g_get_home_dir (), "made", NULL);

	gtk_entry_set_text (GTK_ENTRY (entry), "touch ~/made");
	gtk_dialog_response (GTK_DIALOG (dialog), GTK_RESPONSE_OK);
	g_assert_null (session_find_window ("Run Application"));
	for (int i = 0; i < 500 && !g_file_test (made, G_FILE_TEST_EXISTS); i++)
		g_usleep (10000);
	g_assert_true (g_file_test (made, G_FILE_TEST_EXISTS));
}

/* The message shows the text as it was typed. */
static void
test_failure (void)
{
	GtkWidget *entry, *dialog = show_run_dialog (&entry);

	gtk_entry_set_text (GTK_ENTRY (entry), "no-such:<program>&");
	gtk_dialog_response (GTK_DIALOG (dialog), GTK_RESPONSE_OK);
	dialog = session_find_window ("Cannot display location 'no-such:<program>&'");
	g_assert_nonnull (dialog);
	gtk_widget_destroy (dialog);
	gtk_widget_destroy (session_find_window ("Run Application"));
}

static void
test_properties (void)
{
	GtkWidget *dialog;

	panel_properties_dialog_present (session_get_panel ());
	dialog = session_find_window ("Panel Properties");
	g_assert_nonnull (dialog);
	gtk_widget_destroy (dialog);
}

int
main (int argc, char **argv)
{
	g_autofree char *folder = NULL;

	session_start (&argc, &argv, "failed to load applet");
	folder = g_build_filename (g_get_home_dir (), "caf\303\251 folder", NULL);
	g_assert_cmpint (g_mkdir (folder, 0700), ==, 0);

	g_test_add_func ("/dialogs/completion", test_completion);
	g_test_add_func ("/dialogs/run", test_run);
	g_test_add_func ("/dialogs/failure", test_failure);
	g_test_add_func ("/dialogs/properties", test_properties);
	return session_run ();
}
