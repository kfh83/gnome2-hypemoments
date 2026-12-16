#include <config.h>

#include "gsm-polkit.h"

#include <glib.h>
#include <signal.h>
#include "util.h"

static GPid polkit_agent_pid = 0;

static void
on_polkit_agent_exit (GPid pid, int status, gpointer user_data)
{
	g_spawn_close_pid (pid);
	if (polkit_agent_pid == pid)
		polkit_agent_pid = 0;
}

void
gsm_polkit_start (void)
{
	char *argv[] = { POLKIT_AGENT_CMD, NULL };
	GError *error = NULL;

	if (polkit_agent_pid != 0)
		return;

	if (!g_file_test (POLKIT_AGENT_CMD, G_FILE_TEST_IS_EXECUTABLE))
		return;

	if (!g_spawn_async (NULL, argv, NULL, G_SPAWN_DO_NOT_REAP_CHILD,
	                    NULL, NULL, &polkit_agent_pid, &error)) {
		gsm_warning ("Failed to start polkit authentication agent: %s\n",
		             error ? error->message : "unknown error");
		g_clear_error (&error);
		polkit_agent_pid = 0;
		return;
	}

	g_child_watch_add (polkit_agent_pid, on_polkit_agent_exit, NULL);
}

void
gsm_polkit_cleanup (void)
{
	if (polkit_agent_pid != 0) {
		kill (polkit_agent_pid, SIGTERM);
		g_spawn_close_pid (polkit_agent_pid);
		polkit_agent_pid = 0;
	}
}
