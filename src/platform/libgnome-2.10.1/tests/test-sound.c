#include <gconf/gconf-client.h>
#include <libbonobo.h>
#include <libgnome/libgnome.h>
#include "played-sound.h"

static GConfClient *client;

static void
set_event_sounds (gboolean enabled)
{
	g_assert_true (gconf_client_set_bool (client, "/desktop/gnome/sound/event_sounds", enabled, NULL));
}

static void
test_file (void)
{
	g_autofree char *path = in_home ("file.wav");

	write_wav ("file.wav", 100);
	gnome_sound_play (path);
	g_assert_cmpint (wait_for_sound (5000), ==, 100);

	gnome_sound_play ("/nonexistent.wav");
	g_assert_cmpint (wait_for_sound (300), ==, 0);
}

static void
test_event (void)
{
	set_event_sounds (TRUE);
	gnome_triggers_do (NULL, NULL, "gnome-2", "login", NULL);
	g_assert_cmpint (wait_for_sound (5000), ==, 200);

	/* A level is an event of the desktop's own list. */
	gnome_triggers_do (NULL, "warning", NULL);
	g_assert_cmpint (wait_for_sound (5000), ==, 300);

	gnome_triggers_do (NULL, NULL, "gnome-2", "unknown", NULL);
	g_assert_cmpint (wait_for_sound (300), ==, 0);
}

static void
test_event_off (void)
{
	set_event_sounds (FALSE);
	gnome_triggers_do (NULL, NULL, "gnome-2", "login", NULL);
	g_assert_cmpint (wait_for_sound (300), ==, 0);
}

/* The user's list replaces the sound of one event, silences another and leaves the rest. */
static void
test_user_list (void)
{
	g_autofree char *own = in_home ("own.wav");
	g_autofree char *list = g_strdup_printf ("[login]\nfile=%s\n[warning]\nfile=\n", own);

	set_event_sounds (TRUE);
	write_wav ("own.wav", 400);
	write_file (".gnome2/sound/events/gnome-2.soundlist", list, -1);
	gnome_config_drop_all ();

	gnome_triggers_do (NULL, NULL, "gnome-2", "login", NULL);
	g_assert_cmpint (wait_for_sound (5000), ==, 400);
	gnome_triggers_do (NULL, NULL, "gnome-2", "warning", NULL);
	g_assert_cmpint (wait_for_sound (300), ==, 0);
	gnome_triggers_do (NULL, NULL, "gnome-2", "info", NULL);
	g_assert_cmpint (wait_for_sound (5000), ==, 500);
}

static void
test_trigger (void)
{
	g_autofree char *path = in_home ("trigger.wav");
	GnomeTrigger trigger = { .type = GTRIG_MEDIAPLAY, .u.media = { path, -1 } };

	set_event_sounds (TRUE);
	write_wav ("trigger.wav", 600);
	gnome_triggers_add_trigger (&trigger, "media", NULL);
	gnome_triggers_do (NULL, NULL, "media", NULL);
	g_assert_cmpint (wait_for_sound (5000), ==, 600);
}

static void
test_wait (void)
{
	g_autofree char *path = in_home ("file.wav");
	gint64 start;

	g_assert_true (gnome_sound_wait (0));

	write_wav ("file.wav", 800);
	gnome_sound_play (path);
	g_assert_false (gnome_sound_wait (0));
	start = g_get_monotonic_time ();
	g_assert_true (gnome_sound_wait (5000));
	g_assert_cmpint (g_get_monotonic_time () - start, <, 4 * G_TIME_SPAN_SECOND);
	g_assert_cmpint (wait_for_sound (300), ==, 800);

	/* A sound that can't play doesn't count. */
	gnome_sound_play ("/nonexistent.wav");
	g_assert_true (gnome_sound_wait (5000));
}

static void
test_shutdown (void)
{
	g_autofree char *path = in_home ("file.wav");

	write_wav ("file.wav", 700);
	gnome_sound_shutdown ();
	gnome_sound_play (path);
	g_assert_cmpint (wait_for_sound (300), ==, 0);
}

int
main (int argc, char **argv)
{
	static const char list[] = "[login]\nfile=login.wav\n[warning]\nfile=warning.wav\n[info]\nfile=info.wav\n";
	GnomeProgram *program;
	g_autofree char *share = in_home ("share");
	g_autofree char *etc = in_home ("etc");
	int result;

	g_test_init (&argc, &argv, NULL);
	write_file ("etc/sound/events/gnome-2.soundlist", list, -1);
	write_wav ("share/sounds/login.wav", 200);
	write_wav ("share/sounds/warning.wav", 300);
	write_wav ("share/sounds/info.wav", 500);
	program = gnome_program_init ("test-sound", "1", LIBGNOME_MODULE, argc, argv,
				      GNOME_PARAM_GNOME_DATADIR, share,
				      GNOME_PARAM_GNOME_SYSCONFDIR, etc,
				      NULL);
	client = gconf_client_get_default ();

	g_test_add_func ("/sound/file", test_file);
	g_test_add_func ("/sound/event", test_event);
	g_test_add_func ("/sound/event-off", test_event_off);
	g_test_add_func ("/sound/user-list", test_user_list);
	g_test_add_func ("/sound/trigger", test_trigger);
	g_test_add_func ("/sound/wait", test_wait);
	g_test_add_func ("/sound/shutdown", test_shutdown);
	result = g_test_run ();

	gnome_sound_shutdown ();
	g_object_unref (client);
	g_object_unref (program);
	g_assert_cmpint (bonobo_debug_shutdown (), ==, 0);
	return result;
}
