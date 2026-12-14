/* Completion of program and file names, in folders of the test's own */
#include <glib/gstdio.h>
#include "panel-run-completion.h"

static char *folder;

static void
add_file (const char *name, int mode)
{
	g_autofree char *path = g_build_filename (folder, name, NULL);
	g_autofree char *parent = g_path_get_dirname (path);

	g_assert_cmpint (g_mkdir_with_parents (parent, 0700), ==, 0);
	g_assert_true (g_file_set_contents (path, "", 0, NULL));
	g_assert_cmpint (g_chmod (path, mode), ==, 0);
}

static void
check (const char *text, const char *expected)
{
	PanelRunCompletion *completion = panel_run_completion_new ();
	g_autofree char *result = panel_run_completion_complete (completion, text);

	g_assert_cmpstr (result, ==, expected);
	panel_run_completion_free (completion);
}

static void
test_programs (void)
{
	check ("gno", "gnome-");
	check ("gnome-c", "gnome-calculator");
	check ("no-such", NULL);
	/* The file isn't executable. */
	check ("gnome-n", NULL);
}

/* A file in the home folder has the name of a program. */
static void
test_same_name (void)
{
	check ("xe", "xeyes");
	check ("xt", "xterm");
}

/* The second lookup uses what the first one found. */
static void
test_repeated (void)
{
	PanelRunCompletion *completion = panel_run_completion_new ();
	const char *texts[] = { "x", "xe", "xey" };

	for (gsize i = 0; i < G_N_ELEMENTS (texts); i++) {
		g_autofree char *result = panel_run_completion_complete (completion, texts[i]);

		g_assert_cmpstr (result, ==, i == 0 ? "x" : "xeyes");
	}
	panel_run_completion_free (completion);
}

static void
test_files (void)
{
	g_autofree char *text = g_build_filename (folder, "home", "Docu", NULL);
	g_autofree char *expected = g_build_filename (folder, "home", "Documents/", NULL);

	check ("Docu", "Documents/");
	check ("Documents/l", "Documents/letter.txt");
	check (text, expected);
	check ("Documents/", NULL);
}

/* Two names share the first byte of a character but not the character. */
static void
test_characters (void)
{
	check ("men", "men");
	check ("caf", "caf");
}

int
main (int argc, char **argv)
{
	g_autofree char *home = NULL, *bin = NULL;

	g_test_init (&argc, &argv, NULL);
	folder = g_dir_make_tmp ("completion-XXXXXX", NULL);
	home = g_build_filename (folder, "home", NULL);
	bin = g_build_filename (folder, "bin", NULL);
	g_setenv ("HOME", home, TRUE);
	g_setenv ("PATH", bin, TRUE);

	add_file ("bin/gnome-calculator", 0700);
	add_file ("bin/gnome-help", 0700);
	add_file ("bin/gnome-notes", 0600);
	add_file ("bin/xeyes", 0700);
	add_file ("bin/xterm", 0700);
	add_file ("home/xterm", 0600);
	add_file ("home/Documents/letter.txt", 0600);
	add_file ("home/caf\303\251", 0600);
	add_file ("home/caf\303\250", 0600);
	add_file ("home/men\303\274", 0600);
	add_file ("home/menu", 0600);

	g_test_add_func ("/completion/programs", test_programs);
	g_test_add_func ("/completion/same-name", test_same_name);
	g_test_add_func ("/completion/repeated", test_repeated);
	g_test_add_func ("/completion/files", test_files);
	g_test_add_func ("/completion/characters", test_characters);
	return g_test_run ();
}
