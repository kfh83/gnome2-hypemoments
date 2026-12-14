/* A program goes on working when the activation server is stopped and has to start again. */
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <libbonobo.h>

/* from bonobo-activation-private.h, which clashes with the public headers */
CORBA_Object bonobo_activation_activation_context_get (void);

/* The script that runs the test is the parent of the server too. */
static pid_t
find_server (void)
{
	g_autofree char *path = g_strdup_printf ("/proc/%d/task/%d/children", getppid (), getppid ());
	g_autofree char *text = NULL;
	g_auto (GStrv) children = NULL;

	g_assert_true (g_file_get_contents (path, &text, NULL, NULL));
	children = g_strsplit (g_strchomp (text), " ", -1);
	for (gsize i = 0; children[i]; i++) {
		g_autofree char *state_path = g_strdup_printf ("/proc/%s/stat", children[i]);
		g_autofree char *state = NULL;

		/* A stopped server stays in the list as a zombie. */
		if (atoi (children[i]) != getpid () && g_file_get_contents (state_path, &state, NULL, NULL) &&
		    !strstr (state, ") Z "))
			return atoi (children[i]);
	}
	return 0;
}

static void
check_activation (int round)
{
	CORBA_Environment ev;
	Bonobo_ServerInfoList *servers;

	/* The library remembers the answer to a query it has already sent. */
	g_autofree char *query = g_strdup_printf ("iid == 'none%d'", round);

	CORBA_exception_init (&ev);
	servers = bonobo_activation_query (query, NULL, &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_nonnull (servers);
	CORBA_free (servers);
	CORBA_exception_free (&ev);
}

static void
set_broken (gpointer connection, gboolean *is_broken)
{
	*is_broken = TRUE;
}

int
main (int argc, char **argv)
{
	g_assert_true (bonobo_init (&argc, argv));
	alarm (20);

	for (int i = 0; i < 3; i++) {
		pid_t server;
		gboolean is_broken = FALSE;

		check_activation (i);
		ORBit_small_listen_for_broken (bonobo_activation_activation_context_get (), G_CALLBACK (set_broken), &is_broken);
		while (!(server = find_server ()))
			g_usleep (10000);
		g_assert_cmpint (kill (server, SIGTERM), ==, 0);
		while (!is_broken)
			g_main_context_iteration (NULL, TRUE);
	}
	return bonobo_debug_shutdown ();
}
