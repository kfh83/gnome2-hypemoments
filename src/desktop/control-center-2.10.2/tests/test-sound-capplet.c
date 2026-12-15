/* Tests for sound-properties-capplet: hidden ESounD toggle, event-sounds guard, NULL bell_flash */

#include <config.h>
#include <glib/gstdio.h>

int sound_capplet_orig_main (int argc, char **argv);
#define main sound_capplet_orig_main
#include "../capplets/sound/sound-properties-capplet.c"
#undef main

static void
test_sound_capplet_setup (void)
{
	GladeXML *dialog;
	GConfClient *client = gconf_client_get_default ();
	GtkWidget *prefs_widget;
	GtkWidget *enable_toggle;
	GtkWidget *events_toggle;
	GtkWidget *events_vbox;
	GtkWidget *win;
	GConfValue *val;

	gconf_client_add_dir (client, "/desktop/gnome/sound", GCONF_CLIENT_PRELOAD_ONELEVEL, NULL);
	gconf_client_add_dir (client, "/apps/metacity/general", GCONF_CLIENT_PRELOAD_ONELEVEL, NULL);
	gconf_client_set_bool (client, EVENT_SOUNDS_KEY, FALSE, NULL);
	gconf_client_set_bool (client, AUDIO_BELL_KEY, TRUE, NULL);
	gconf_client_set_bool (client, VISUAL_BELL_KEY, FALSE, NULL);
	gconf_client_set_string (client, VISUAL_BELL_TYPE_KEY, "frame_flash", NULL);

	/* bell_flash_to_widget must accept NULL GConfValue safely. */
	val = bell_flash_to_widget (NULL, NULL);
	g_assert_nonnull (val);
	g_assert_cmpint (val->type, ==, GCONF_VALUE_INT);
	gconf_value_free (val);

	dialog = glade_xml_new (g_getenv ("TEST_SOUND_GLADE"), "prefs_widget", NULL);
	g_assert_nonnull (dialog);
	setup_dialog (dialog, NULL);

	prefs_widget = glade_xml_get_widget (dialog, "prefs_widget");
	enable_toggle = glade_xml_get_widget (dialog, "enable_toggle");
	events_toggle = glade_xml_get_widget (dialog, "events_toggle");
	events_vbox = glade_xml_get_widget (dialog, "events_vbox");

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	gtk_container_add (GTK_CONTAINER (win), prefs_widget);
	gtk_widget_show_all (win);
	while (gtk_events_pending ())
		gtk_main_iteration ();

	/* Obsolete ESounD toggle stays hidden even after gtk_widget_show_all(). */
	g_assert_true (gtk_widget_get_no_show_all (enable_toggle));
	g_assert_false (GTK_WIDGET_VISIBLE (enable_toggle));

	/* "Sounds for events" directly guards events_vbox sensitivity. */
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (events_toggle), FALSE);
	while (gtk_events_pending ())
		gtk_main_iteration ();
	g_assert_false (GTK_WIDGET_SENSITIVE (events_vbox));

	/* When libgnomeui has not been installed to sysconfdir yet, toggling event_sounds to TRUE
	 * makes libgnomeui warn about missing gtk-events-2.soundlist; allow that unrelated warning. */
	if (!g_file_test (SYSCONFDIR "/sound/events/gtk-events-2.soundlist", G_FILE_TEST_EXISTS))
		g_test_expect_message ("Gnome", G_LOG_LEVEL_WARNING, "*invalid gnome config path*");
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (events_toggle), TRUE);
	while (gtk_events_pending ())
		gtk_main_iteration ();
	g_assert_true (GTK_WIDGET_SENSITIVE (events_vbox));

	gtk_widget_destroy (win);
	g_object_unref (dialog);
	g_object_unref (client);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 2);
	g_assert_nonnull (folder);
	g_setenv ("HOME", folder, TRUE);
	g_setenv ("TEST_SOUND_GLADE", argv[1], TRUE);

	gnome_program_init ("test-sound-capplet", VERSION, LIBGNOMEUI_MODULE, argc, argv,
	                    GNOME_CLIENT_PARAM_SM_CONNECT, FALSE, NULL);

	g_test_add_func ("/sound-capplet/setup-no-esd", test_sound_capplet_setup);
	status = g_test_run ();
	return status;
}
