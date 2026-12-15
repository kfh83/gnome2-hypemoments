#include <eel/eel-debug.h>
#include <glib.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <unistd.h>

/* Runs a child under ptrace that logs a warning in the domain, and reports whether the child stopped with SIGINT, as a
 * debugger would see it. */
static gboolean
warning_stops_in_debugger (const char *domain)
{
	pid_t child = fork ();
	g_assert_cmpint (child, >=, 0);
	if (child == 0) {
		ptrace (PTRACE_TRACEME, 0, NULL, NULL);
		raise (SIGSTOP);
		g_log_set_always_fatal (G_LOG_FATAL_MASK);
		eel_make_warnings_and_criticals_stop_in_debugger ();
		g_log (domain, G_LOG_LEVEL_WARNING, "test warning");
		_exit (0);
	}

	gboolean stopped = FALSE;
	for (;;) {
		int status;
		g_assert_cmpint (waitpid (child, &status, 0), ==, child);
		if (WIFEXITED (status) || WIFSIGNALED (status))
			break;
		int32_t sig = WSTOPSIG (status);
		if (sig == SIGINT)
			stopped = TRUE;
		ptrace (PTRACE_CONT, child, NULL, (void *) (intptr_t) (sig == SIGINT || sig == SIGSTOP ? 0 : sig));
	}
	return stopped;
}

static void
test_listed_domain (void)
{
	g_assert_true (warning_stops_in_debugger ("Eel"));
}

static void
test_hardware_domain (void)
{
	g_assert_true (warning_stops_in_debugger ("Nautilus-Hardware"));
}

static void
test_mozilla_domain (void)
{
	g_assert_true (warning_stops_in_debugger ("Nautilus-Mozilla"));
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/debug/listed-domain", test_listed_domain);
	g_test_add_func ("/debug/hardware-domain", test_hardware_domain);
	g_test_add_func ("/debug/mozilla-domain", test_mozilla_domain);
	return g_test_run ();
}
