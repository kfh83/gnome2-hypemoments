#include <string.h>
#include <glib/gstdio.h>
#include <libgnome/libgnome.h>

static int calls;

static void
count_call (char *msg, char *level, char *supinfo[])
{
	g_assert_cmpstr (msg, ==, "message");
	calls++;
}

static void
test_function (void)
{
	GnomeTrigger trigger = { .type = GTRIG_FUNCTION, .u.function = count_call, .level = "warning" };

	calls = 0;
	gnome_triggers_add_trigger (&trigger, "function", "part", NULL);
	gnome_triggers_do ("message", "warning", "function", "part", NULL);
	g_assert_cmpint (calls, ==, 1);
	gnome_triggers_do ("message", "error", "function", "part", NULL);
	gnome_triggers_do ("message", "warning", "function", "other", NULL);
	g_assert_cmpint (calls, ==, 1);
}

/* Triggers without a section run for every event. */
static void
test_top_level (void)
{
	GnomeTrigger trigger = { .type = GTRIG_FUNCTION, .u.function = count_call };
	int i;

	calls = 0;
	for (i = 0; i < 64; i++)
		gnome_triggers_add_trigger (&trigger, NULL);
	gnome_triggers_do ("message", NULL, "top", NULL);
	g_assert_cmpint (calls, ==, 64);
}

static void
test_no_action (void)
{
	GnomeTrigger trigger = { .type = GTRIG_NONE };

	gnome_triggers_add_trigger (&trigger, "none", NULL);
	gnome_triggers_do ("message", NULL, "none", NULL);
}

static void
test_command (void)
{
	g_autofree char *script = g_build_filename (g_getenv ("HOME"), "script", NULL);
	g_autofree char *output = g_build_filename (g_getenv ("HOME"), "output", NULL);
	g_autofree char *code = g_strdup_printf ("#!/bin/sh\necho \"$@\" > '%s'\n", output);
	g_autofree char *text = NULL;
	GnomeTrigger trigger = { .type = GTRIG_COMMAND, .u.command = script };

	g_assert_true (g_file_set_contents (script, code, -1, NULL));
	g_assert_cmpint (g_chmod (script, 0700), ==, 0);
	gnome_triggers_add_trigger (&trigger, "command", NULL);
	gnome_triggers_do ("message", "info", "command", NULL);
	g_assert_true (g_file_get_contents (output, &text, NULL, NULL));
	g_assert_cmpstr (text, ==, "message info command\n");
}

/* A command that can't start doesn't leave a second copy of this program running. */
static void
test_missing_command (void)
{
	g_autofree char *path = g_build_filename (g_getenv ("HOME"), "copies", NULL);
	g_autofree char *text = NULL;
	GnomeTrigger trigger = { .type = GTRIG_COMMAND, .u.command = "/nonexistent/program" };
	FILE *file;

	gnome_triggers_add_trigger (&trigger, "missing", NULL);
	gnome_triggers_do ("message", "info", "missing", NULL);

	file = g_fopen (path, "a");
	g_assert_nonnull (file);
	fputc ('x', file);
	fclose (file);
	g_assert_true (g_file_get_contents (path, &text, NULL, NULL));
	g_assert_cmpstr (text, ==, "x");
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/triggers/function", test_function);
	g_test_add_func ("/triggers/no-action", test_no_action);
	g_test_add_func ("/triggers/command", test_command);
	g_test_add_func ("/triggers/missing-command", test_missing_command);
	g_test_add_func ("/triggers/top-level", test_top_level);
	return g_test_run ();
}
