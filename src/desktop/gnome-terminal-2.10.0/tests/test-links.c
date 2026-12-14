#include "in-terminal.h"
#include <string.h>

/* The kinds of terminal-screen.c */
enum { AS_IS, DEFAULT_TO_HTTP, MAILTO, SKEY };

/* Finds what a click on a text of the screen would open. */
static char *
link_at (const char *text, int *kind, gboolean skey)
{
	GtkWidget *widget = terminal_screen_get_widget (first_screen ());
	g_autofree char *all = screen_text ();
	g_auto (GStrv) lines = g_strsplit (all, "\n", -1);

	for (int row = 0; lines[row]; row++) {
		const char *place = strstr (lines[row], text);

		if (place) {
			int column = (int) (place - lines[row]) + 2;

			return skey ? terminal_widget_skey_check_match (widget, column, row, kind)
			            : terminal_widget_check_match (widget, column, row, kind);
		}
	}
	g_error ("%s isn't on the screen", text);
}

static void
check_link (const char *text, const char *expected, int expected_kind)
{
	int kind = -1;
	g_autofree char *link = link_at (text, &kind, FALSE);

	g_assert_cmpstr (link, ==, expected);
	if (expected)
		g_assert_cmpint (kind, ==, expected_kind);
}

static void
test_links (void)
{
	WAIT_FOR (screen_has ("finished"));
	check_link ("http://", "http://example.org/a?b=1", AS_IS);
	check_link ("nntp://", "nntp://news.example.org/group", AS_IS);
	check_link ("www.", "www.example.org", DEFAULT_TO_HTTP);
	check_link ("someone@", "someone@example.org", MAILTO);
	check_link ("plain", NULL, 0);
}

static void
test_skey (void)
{
	TerminalProfile *profile = terminal_screen_get_profile (first_screen ());
	g_autofree char *challenge = NULL;
	char *gone = NULL;
	int kind = -1;

	WAIT_FOR (screen_has ("finished"));
	challenge = link_at ("s/key", &kind, TRUE);
	g_assert_cmpstr (challenge, ==, "s/key 099 test");
	g_assert_cmpint (kind, ==, SKEY);

	/* A changed setting reads the whole profile again. */
	terminal_profile_set_scrollback_lines (profile, 600);
	WAIT_FOR (terminal_profile_get_scrollback_lines (profile) == 600);
	terminal_profile_set_use_skey (profile, FALSE);
	WAIT_FOR (!terminal_profile_get_use_skey (profile));
	run_main_loop (100);
	gone = link_at ("s/key", &kind, TRUE);
	g_assert_null (gone);
	terminal_profile_set_use_skey (profile, TRUE);
	WAIT_FOR (terminal_profile_get_use_skey (profile));
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	load_schemas ();

	ADD_TEST ("/links/addresses", test_links,
	          "--disable-factory -x sh -c 'printf \"http://example.org/a?b=1\\nnntp://news.example.org/group\\n"
	          "www.example.org\\nsomeone@example.org\\nplain words\\nfinished\\n\"; sleep 60'");
	ADD_TEST ("/links/skey", test_skey,
	          "--disable-factory -x sh -c 'printf \"s/key 099 test\\nfinished\\n\"; sleep 60'");

	return g_test_run ();
}
