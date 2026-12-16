#include "session.h"
#include <gconf/gconf-client.h>
#include "played-sound.h"

static void
set_event_sounds (gboolean enabled)
{
	GConfClient *client = gconf_client_get_default ();

	g_assert_true (gconf_client_set_bool (client, "/desktop/gnome/sound/event_sounds", enabled, NULL));
	run_pending ();
	g_object_unref (client);
}

/* Clicking a button plays the sound of the click, as soon as sounds are on. */
static void
test_click (void)
{
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL), *button = gtk_button_new_with_label ("Button");

	gtk_container_add (GTK_CONTAINER (window), button);
	gtk_widget_show_all (window);
	run_pending ();

	gtk_button_clicked (GTK_BUTTON (button));
	g_assert_cmpint (wait_for_sound (300), ==, 0);

	set_event_sounds (TRUE);
	gtk_button_clicked (GTK_BUTTON (button));
	g_assert_cmpint (wait_for_sound (5000), ==, 100);

	set_event_sounds (FALSE);
	gtk_button_clicked (GTK_BUTTON (button));
	g_assert_cmpint (wait_for_sound (300), ==, 0);
	gtk_widget_destroy (window);
}

static void
test_message (void)
{
	GtkWidget *dialog;

	set_event_sounds (TRUE);
	dialog = gtk_message_dialog_new (NULL, 0, GTK_MESSAGE_WARNING, GTK_BUTTONS_CLOSE, "Message");
	gtk_widget_show (dialog);
	run_pending ();
	g_assert_cmpint (wait_for_sound (5000), ==, 200);
	gtk_widget_destroy (dialog);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program;
	g_autofree char *share = in_home ("share");
	g_autofree char *etc = in_home ("etc");
	int result;

	g_test_init (&argc, &argv, NULL);
	write_file ("etc/sound/events/gtk-events-2.soundlist",
		    "[__section_info__]\ndescription=User interface events\n\n[clicked]\nfile=click.wav\n", -1);
	write_file ("etc/sound/events/gnome-2.soundlist", "[warning]\nfile=warning.wav\n", -1);
	write_wav ("share/sounds/click.wav", 100);
	write_wav ("share/sounds/warning.wav", 200);
	program = gnome_program_init ("test-sound", "1", LIBGNOMEUI_MODULE, argc, argv,
				      LIBGNOMEUI_PARAM_CRASH_DIALOG, FALSE,
				      GNOME_PARAM_GNOME_DATADIR, share,
				      GNOME_PARAM_GNOME_SYSCONFDIR, etc,
				      NULL);
	g_test_add_func ("/sound/click", test_click);
	g_test_add_func ("/sound/message", test_message);
	result = end_session (program);
	gnome_sound_shutdown ();
	return result;
}
