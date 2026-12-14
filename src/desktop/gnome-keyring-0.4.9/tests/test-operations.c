#include "daemon.h"

typedef struct {
	guint calls;
	gboolean destroyed;
	GnomeKeyringResult result;
	char *password;
	guint32 id;
} Answer;

static void
destroy_cb (gpointer data)
{
	Answer *answer = data;

	g_assert_cmpuint (answer->calls, ==, 1);
	g_assert_false (answer->destroyed);
	answer->destroyed = TRUE;
}

static void
id_cb (GnomeKeyringResult result, guint32 id, gpointer data)
{
	Answer *answer = data;

	answer->calls++;
	answer->result = result;
	answer->id = id;
}

static void
passwords_cb (GnomeKeyringResult result, GList *list, gpointer data)
{
	Answer *answer = data;

	answer->calls++;
	answer->result = result;
	if (list != NULL)
		answer->password = g_strdup (((GnomeKeyringNetworkPasswordData *) list->data)->password);
}

static void
store (const char *password, Answer *answer)
{
	gnome_keyring_set_network_password ("session", NULL, NULL, "server", NULL, NULL, NULL, 0, password, id_cb, answer, destroy_cb);
}

static gpointer
find (Answer *answer)
{
	return gnome_keyring_find_network_password (NULL, NULL, "server", NULL, NULL, NULL, 0, passwords_cb, answer, destroy_cb);
}

static void
test_callback (void)
{
	Answer stored = { 0 }, found = { 0 };
	char password[] = "secret";

	store (password, &stored);
	/* The request keeps a copy. */
	password[0] = 'x';
	/* No callback runs before the main loop does. */
	g_assert_cmpuint (stored.calls, ==, 0);
	test_wait (&stored.destroyed);
	assert_result (stored.result, OK);
	g_assert_cmpuint (stored.id, !=, 0);

	find (&found);
	test_wait (&found.destroyed);
	assert_result (found.result, OK);
	g_assert_cmpstr (found.password, ==, "secret");
	g_free (found.password);
}

static void
test_cancel (void)
{
	Answer answer = { 0 }, later = { 0 };
	gpointer request;

	request = find (&answer);
	gnome_keyring_cancel_request (request);
	gnome_keyring_cancel_request (request);
	g_assert_cmpuint (answer.calls, ==, 0);
	test_wait (&answer.destroyed);
	assert_result (answer.result, CANCELLED);
	g_assert_null (answer.password);

	/* The next request gives the thread of the cancelled one time to end. */
	find (&later);
	test_wait (&later.destroyed);
	assert_result (later.result, OK);
	g_free (later.password);
	g_assert_cmpuint (answer.calls, ==, 1);
}

static void
test_no_service (void)
{
	Answer answer = { 0 };

	test_daemon_stop ();
	find (&answer);
	test_wait (&answer.destroyed);
	assert_result (answer.result, NO_KEYRING_DAEMON);
	test_daemon_start ();
}

int
main (int argc, char *argv[])
{
	int status;

	g_test_init (&argc, &argv, NULL);
	test_bus_start ();
	test_daemon_start ();

	g_test_add_func ("/operations/callback", test_callback);
	g_test_add_func ("/operations/cancel", test_cancel);
	g_test_add_func ("/operations/no-service", test_no_service);
	status = g_test_run ();

	test_daemon_stop ();
	test_bus_stop ();
	return status;
}
