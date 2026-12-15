/* Program name completion and macros of the command line applet */

#include <config.h>

#include <string.h>
#include <glib/gstdio.h>

#include "cmd_completion.h"
#include "macro.h"

static MCMacro *
new_macro (const char *pattern, const char *command)
{
	MCMacro *macro = g_new0 (MCMacro, 1);

	macro->pattern = g_strdup (pattern);
	macro->command = g_strdup (command);
	g_assert_cmpint (regcomp (&macro->regex, pattern, REG_EXTENDED), ==, 0);
	return macro;
}

static void
free_macro (gpointer data)
{
	MCMacro *macro = data;

	regfree (&macro->regex);
	g_free (macro->pattern);
	g_free (macro->command);
	g_free (macro);
}

static void
test_expand (void)
{
	MCData mc = { 0 };
	g_autofree char *web = NULL, *long_address = NULL, *expanded = NULL;

	mc.preferences.macros = g_slist_append (mc.preferences.macros, new_macro ("^(http://.*)$", "gnome-open \\1"));
	mc.preferences.macros = g_slist_append (mc.preferences.macros, new_macro ("^g: *(.*) (.*)$", "find \\2 \\1 \\12 \\3"));

	web = mc_macro_expand_command (&mc, "http://example.org");
	g_assert_cmpstr (web, ==, "gnome-open http://example.org");

	/* A part that the match doesn't have, or that the pattern doesn't name, is left out. */
	expanded = mc_macro_expand_command (&mc, "g: a b");
	g_assert_cmpstr (expanded, ==, "find b a  ");
	g_free (expanded);

	expanded = mc_macro_expand_command (&mc, "ls -l");
	g_assert_cmpstr (expanded, ==, "ls -l");
	g_free (expanded);

	/* The result has no length limit. */
	long_address = g_strnfill (4000, 'a');
	memcpy (long_address, "http://", 7);
	expanded = mc_macro_expand_command (&mc, long_address);
	g_assert_true (g_str_has_prefix (expanded, "gnome-open http://"));
	g_assert_cmpuint (strlen (expanded), ==, strlen ("gnome-open ") + 4000);

	g_slist_free_full (mc.preferences.macros, free_macro);
}

static void
add_file (const char *folder, const char *name, gint32 mode)
{
	g_autofree char *path = g_build_filename (folder, name, NULL);

	g_assert_true (g_file_set_contents (path, "", 0, NULL));
	g_assert_cmpint (g_chmod (path, mode), ==, 0);
}

static void
test_complete (void)
{
	MCData mc = { 0 };
	const char *top = g_getenv ("TEST_FOLDER");
	g_autofree char *first = g_build_filename (top, "first", NULL);
	g_autofree char *second = g_build_filename (top, "second", NULL);
	g_autofree char *folder = g_build_filename (first, "foodir", NULL);
	g_autofree char *path = g_strjoin (":", first, second, "", "/nonexistent", NULL);
	g_autofree char *completed = NULL;

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (second, 0700), ==, 0);
	add_file (first, "foobar", 0700);
	add_file (second, "foobaz", 0700);
	add_file (second, "foobar", 0700);
	add_file (first, "other", 0700);
	add_file (first, "foonot", 0600);
	g_setenv ("PATH", path, TRUE);

	/* Folders and files that can't run don't count. */
	completed = mc_cmd_completion (&mc, "fo");
	g_assert_cmpstr (completed, ==, "fooba");
	g_free (completed);
	completed = mc_cmd_completion (&mc, "foobaz");
	g_assert_cmpstr (completed, ==, "foobaz");
	g_free (completed);
	completed = mc_cmd_completion (&mc, "oth");
	g_assert_cmpstr (completed, ==, "other");
	g_free (completed);
	g_assert_null (mc_cmd_completion (&mc, "foon"));
	g_assert_null (mc_cmd_completion (&mc, "x"));
	g_assert_null (mc_cmd_completion (&mc, ""));

	/* A macro prefix and the spaces after it stay. */
	mc.preferences.macros = g_slist_append (NULL, new_macro ("x:", "xterm -e $1"));
	completed = mc_cmd_completion (&mc, "x:  ot");
	g_assert_cmpstr (completed, ==, "x:  other");
	g_slist_free_full (mc.preferences.macros, free_macro);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/command-line/expand", test_expand);
	g_test_add_func ("/command-line/complete", test_complete);
	return g_test_run ();
}
