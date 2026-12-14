#include <sys/wait.h>
#include "session.h"
#include "session-manager.h"

static int saves, questions, cancelled;

static void
question_cb (GnomeClient *client, gint key, GnomeDialogType type, gpointer data)
{
	g_assert_cmpint (type, ==, GNOME_DIALOG_NORMAL);
	g_assert_true (data == &saves);
	/* The user cancels the first time. */
	gnome_interaction_key_return (key, questions++ == 0);
}

static gboolean
save_cb (GnomeClient *client, gint phase, GnomeSaveStyle style, gboolean shutdown, GnomeInteractStyle interact, gboolean fast, gpointer data)
{
	g_assert_cmpint (style, ==, GNOME_SAVE_BOTH);
	g_assert_true (shutdown);
	saves++;
	gnome_client_request_interaction (client, GNOME_DIALOG_NORMAL, question_cb, &saves);
	return TRUE;
}

static void
cancelled_cb (GnomeClient *client, gpointer data)
{
	cancelled++;
}

static void
die_cb (GnomeClient *client, gpointer data)
{
	gtk_main_quit ();
}

static gboolean
timeout_cb (gpointer data)
{
	g_error ("The session manager doesn't answer.");
	return FALSE;
}

/* The program saves, cancels the end of the session, saves again and ends. */
static void
test_save (void)
{
	GnomeClient *client = gnome_master_client ();
	guint timeout = g_timeout_add_seconds (30, timeout_cb, NULL);

	g_assert_true (GNOME_CLIENT_CONNECTED (client));
	g_assert_nonnull (gnome_client_get_id (client));
	g_signal_connect (client, "save_yourself", G_CALLBACK (save_cb), NULL);
	g_signal_connect (client, "shutdown_cancelled", G_CALLBACK (cancelled_cb), NULL);
	g_signal_connect (client, "die", G_CALLBACK (die_cb), NULL);
	gtk_main ();
	g_source_remove (timeout);

	g_assert_cmpint (saves, ==, 2);
	g_assert_cmpint (questions, ==, 2);
	g_assert_cmpint (cancelled, ==, 1);
}

static void
test_config_prefix (void)
{
	GnomeClient *client = gnome_client_new_without_connection ();

	g_assert_cmpstr (gnome_client_get_config_prefix (client), ==, gnome_client_get_global_config_prefix (client));
	g_object_ref_sink (client);
	g_object_unref (client);
}

int
main (int argc, char **argv)
{
	pid_t manager = start_session_manager ();
	GnomeProgram *program = start_session ("test-session", argc, argv);
	int result, status;

	g_test_add_func ("/session/save", test_save);
	g_test_add_func ("/session/config-prefix", test_config_prefix);
	result = g_test_run ();
	gnome_client_disconnect (gnome_master_client ());
	g_assert_cmpint (waitpid (manager, &status, 0), ==, manager);
	g_assert_true (WIFEXITED (status) && WEXITSTATUS (status) == 0);
	run_pending ();
	g_object_unref (program);
	g_assert_cmpint (bonobo_ui_debug_shutdown (), ==, 0);
	return result;
}
