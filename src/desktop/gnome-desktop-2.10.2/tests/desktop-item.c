/* Reading, changing, saving and launching desktop items */
#include "session.h"

#include <signal.h>
#include <sys/resource.h>
#include <glib/gstdio.h>
#include <libgnome/gnome-desktop-item.h>

static char *directory;

static char *
path_in_directory (const char *name)
{
	return g_build_filename (directory, name, NULL);
}

static GnomeDesktopItem *
parse (const char *text)
{
	g_autoptr(GError) error = NULL;
	GnomeDesktopItem *item = gnome_desktop_item_new_from_string ("file:///tmp/editor.desktop", text, strlen (text), 0, &error);

	g_assert_no_error (error);
	return item;
}

static char *
save (GnomeDesktopItem *item, const char *path)
{
	g_autofree char *uri = g_filename_to_uri (path, NULL, NULL);
	g_autoptr(GError) error = NULL;
	char *text = NULL;

	gnome_desktop_item_save (item, uri, TRUE, &error);
	g_assert_no_error (error);
	g_file_get_contents (path, &text, NULL, &error);
	g_assert_no_error (error);
	return text;
}

static void
test_round_trip (void)
{
	const char *text =
		"[Desktop Entry]\nVersion=1.0\nEncoding=UTF-8\nName=Editor\nName[de]=Schreiber\nType=Application\n"
		"Exec=editor\\\\t \\t%F\nTerminal=false\nMimeType=text/plain;text/html;\n"
		"\n[Desktop Action New]\nName=New\nExec=editor --new\n";
	g_autofree char *path = path_in_directory ("round-trip.desktop");
	GnomeDesktopItem *item = parse (text);
	GnomeDesktopItem *copy = gnome_desktop_item_copy (item);
	g_autofree char *saved = save (copy, path);

	g_assert_cmpstr (saved, ==, text);
	g_assert_cmpstr (gnome_desktop_item_get_string (copy, "Exec"), ==, "editor\\t \t%F");
	g_assert_cmpstr (gnome_desktop_item_get_string (copy, "Desktop Action New/Exec"), ==, "editor --new");
	g_assert_cmpstr (gnome_desktop_item_get_localestring_lang (copy, "Name", "de"), ==, "Schreiber");
	g_assert_cmpint (gnome_desktop_item_get_entry_type (copy), ==, GNOME_DESKTOP_ITEM_TYPE_APPLICATION);
	gnome_desktop_item_unref (copy);
	gnome_desktop_item_unref (item);
}

static void
test_repeated_keys (void)
{
	GnomeDesktopItem *item = parse ("[Desktop Entry]\nEncoding=UTF-8\nEncoding=UTF-8\nName=A\nName=B\n[Other]\nKey=1\nKey=2\n");

	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Name"), ==, "B");
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Other/Key"), ==, "2");
	gnome_desktop_item_unref (item);
}

static void
test_length_of_string (void)
{
	const char *text = "[Desktop Entry]\nName=Editor\nComment=Cut off here";
	GnomeDesktopItem *item = gnome_desktop_item_new_from_string (NULL, text, -1, 0, NULL);

	g_assert_nonnull (item);
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Comment"), ==, "Cut off here");
	gnome_desktop_item_unref (item);

	item = gnome_desktop_item_new_from_string (NULL, text, strlen (text) - strlen (" here"), 0, NULL);
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Comment"), ==, "Cut off");
	gnome_desktop_item_unref (item);
}

static void
test_unknown_encoding (void)
{
	const char *text = "[Desktop Entry]\nEncoding=EBCDIC\nName=Editor\n";
	g_autoptr(GError) error = NULL;

	g_assert_null (gnome_desktop_item_new_from_string ("file:///tmp/ebcdic.desktop", text, strlen (text), 0, &error));
	g_assert_error (error, GNOME_DESKTOP_ITEM_ERROR, GNOME_DESKTOP_ITEM_ERROR_UNKNOWN_ENCODING);
	g_assert_nonnull (strstr (error->message, "file:///tmp/ebcdic.desktop"));
}

static void
test_long_values (void)
{
	g_autofree char *value = g_strnfill (20000, 'x');
	g_autofree char *text = g_strdup_printf ("[Desktop Entry]\nEncoding=UTF-8\nName=Editor\nX-Long=%s\nComment=After\n", value);
	GnomeDesktopItem *item = parse (text);

	g_assert_cmpstr (gnome_desktop_item_get_string (item, "X-Long"), ==, value);
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Comment"), ==, "After");
	gnome_desktop_item_unref (item);
}

static void
test_carriage_returns (void)
{
	GnomeDesktopItem *item = parse ("[Desktop Entry]\r\nEncoding=UTF-8\r\nName=Editor\r\n");

	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Name"), ==, "Editor");
	gnome_desktop_item_unref (item);
}

static void
test_space_around_equals_sign (void)
{
	g_autofree char *path = path_in_directory ("space.desktop");
	g_autofree char *saved = NULL;
	GnomeDesktopItem *item = parse ("[Desktop Entry]\nEncoding=UTF-8\nName =  Editor\nComment=\\sIndented\n");

	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Name"), ==, "Editor");
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Comment"), ==, " Indented");
	saved = save (item, path);
	g_assert_nonnull (strstr (saved, "\nComment=\\sIndented\n"));
	gnome_desktop_item_unref (item);
}

static void
test_missing_name (void)
{
	GnomeDesktopItem *item = parse ("[Desktop Entry]\nEncoding=UTF-8\nExec=editor\n");

	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Name"), ==, "editor.desktop");
	gnome_desktop_item_unref (item);

	item = parse ("[Desktop Entry]\nEncoding=UTF-8\nName[de]=Schreiber\nName[en_GB]=Editor\n");
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Name"), ==, "Editor");
	gnome_desktop_item_unref (item);
}

static void
test_languages (void)
{
	GnomeDesktopItem *item = gnome_desktop_item_new ();
	g_autoptr(GList) languages = NULL;

	gnome_desktop_item_set_localestring_lang (item, "Name", "de", "Schreiber");
	gnome_desktop_item_set_localestring_lang (item, "Name", "fr", NULL);
	languages = gnome_desktop_item_get_languages (item, NULL);
	g_assert_cmpuint (g_list_length (languages), ==, 1);
	g_assert_cmpstr (languages->data, ==, "de");

	gnome_desktop_item_clear_localestring (item, "Name");
	g_assert_null (gnome_desktop_item_get_localestring_lang (item, "Name", "de"));
	gnome_desktop_item_unref (item);
}

static void
test_write_error (void)
{
	g_autofree char *path = path_in_directory ("full.desktop");
	g_autofree char *uri = g_filename_to_uri (path, NULL, NULL);
	g_autoptr(GError) error = NULL;
	GnomeDesktopItem *item = gnome_desktop_item_new ();
	struct rlimit limit, small;

	/* A file can't grow beyond 10 bytes, as on a full disk. */
	signal (SIGXFSZ, SIG_IGN);
	getrlimit (RLIMIT_FSIZE, &limit);
	small = limit;
	small.rlim_cur = 10;
	setrlimit (RLIMIT_FSIZE, &small);
	gnome_desktop_item_save (item, uri, TRUE, &error);
	setrlimit (RLIMIT_FSIZE, &limit);

	g_assert_nonnull (error);
	g_assert_nonnull (strstr (error->message, uri));
	gnome_desktop_item_unref (item);
}

static void
test_read_error (void)
{
	g_autoptr(GError) error = NULL;

	/* A regular file whose first byte can't be read */
	g_assert_null (gnome_desktop_item_new_from_file ("/proc/self/mem", 0, &error));
	g_assert_nonnull (error);
}

static void
test_sort_order (void)
{
	g_autofree char *menu = path_in_directory ("My 100% menu");
	g_autofree char *order = g_build_filename (menu, ".order", NULL);
	g_autofree char *description = g_build_filename (menu, ".directory", NULL);
	GnomeDesktopItem *item;

	g_mkdir (menu, 0700);
	g_file_set_contents (order, "b.desktop\na.desktop\n", -1, NULL);
	item = gnome_desktop_item_new_from_file (menu, 0, NULL);
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "SortOrder"), ==, "b.desktop;a.desktop;");
	gnome_desktop_item_unref (item);

	g_file_set_contents (description, "[Desktop Entry]\nEncoding=UTF-8\nName=Menu\n", -1, NULL);
	item = gnome_desktop_item_new_from_file (menu, 0, NULL);
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "Name"), ==, "Menu");
	g_assert_cmpint (gnome_desktop_item_get_entry_type (item), ==, GNOME_DESKTOP_ITEM_TYPE_DIRECTORY);
	g_assert_cmpstr (gnome_desktop_item_get_string (item, "SortOrder"), ==, "b.desktop;a.desktop;");
	gnome_desktop_item_unref (item);
}

static void
test_exists (void)
{
	const struct {
		const char *text;
		gboolean    exists;
	} cases[] = {
		{"Type=Application\nExec=sh\n", TRUE},
		{"Type=Application\nExec=sh\nTryExec=\n", TRUE},
		{"Type=Application\nExec=sh\nTryExec=/no/such/program\n", FALSE},
		{"Type=Application\nExec=/no/such/program\n", FALSE},
		{"Type=Application\n", FALSE},
		{"Type=Link\nURL=http://localhost/\n", TRUE},
	};
	gsize i;

	for (i = 0; i < G_N_ELEMENTS (cases); i++) {
		g_autofree char *text = g_strconcat ("[Desktop Entry]\nEncoding=UTF-8\nName=A\n", cases[i].text, NULL);
		GnomeDesktopItem *item = parse (text);

		g_assert_cmpint (gnome_desktop_item_exists (item), ==, cases[i].exists);
		gnome_desktop_item_unref (item);
	}
}

/* Launches a program that writes its arguments or its environment, and returns what it wrote.
 * Each started copy writes one line or, with the environment, one line for each variable. */
static char *
launch (const char *exec, GList *files, GnomeDesktopItemLaunchFlags flags, gboolean on_screen, guint lines)
{
	g_autofree char *program = path_in_directory ("record");
	g_autofree char *output = path_in_directory ("recorded");
	g_autofree char *script = g_strdup_printf ("#!/bin/sh\n[ \"$1\" = environment ] && env >> '%s' && exit\n"
						   "IFS='|'; echo \"$*\" >> '%s'\n", output, output);
	g_autofree char *text = g_strdup_printf ("[Desktop Entry]\nEncoding=UTF-8\nName=It's\nType=Application\n"
						 "Icon=edit\nStartupNotify=true\nExec=%s %s\n", program, exec);
	g_autoptr(GError) error = NULL;
	GnomeDesktopItem *item = parse (text);
	char *recorded = NULL;
	int i, pid;

	g_unlink (output);
	g_file_set_contents (program, script, -1, NULL);
	g_chmod (program, 0700);
	if (on_screen)
		pid = gnome_desktop_item_launch_on_screen (item, files, flags, gdk_screen_get_default (), -1, &error);
	else
		pid = gnome_desktop_item_launch (item, files, flags, &error);
	g_assert_no_error (error);
	g_assert_cmpint (pid, >, 0);

	for (i = 0; i < 500; i++) {
		g_clear_pointer (&recorded, g_free);
		if (g_file_get_contents (output, &recorded, NULL, NULL)) {
			g_auto(GStrv) split = g_strsplit (recorded, "\n", -1);

			if (g_strv_length (split) > lines)
				break;
		}
		g_usleep (10000);
	}
	gnome_desktop_item_unref (item);
	g_assert_nonnull (recorded);
	return recorded;
}

static void
test_launch_arguments (void)
{
	const struct {
		const char                  *exec;
		GnomeDesktopItemLaunchFlags  flags;
		guint                        lines;
		const char                  *recorded;
	} cases[] = {
		{"a 'b c' %%", 0, 1, "a|b c|%\n"},
		{"%F end", 0, 1, "/tmp/it's|/tmp/b c|end\n"},
		{"%U", 0, 1, "file:///tmp/it's|http://localhost/|file:///tmp/b%20c\n"},
		{"%N", 0, 1, "it's|b c\n"},
		{"%i %c", 0, 1, "--icon=edit|It's\n"},
		{"%u", GNOME_DESKTOP_ITEM_LAUNCH_ONLY_ONE, 1, "file:///tmp/it's\n"},
		{"a", GNOME_DESKTOP_ITEM_LAUNCH_APPEND_PATHS, 1, "a|/tmp/it's|/tmp/b c\n"},
	};
	g_autoptr(GList) files = NULL;
	g_autofree char *recorded = NULL;
	gsize i;

	files = g_list_append (files, (gpointer) "file:///tmp/it's");
	files = g_list_append (files, (gpointer) "http://localhost/");
	files = g_list_append (files, (gpointer) "file:///tmp/b%20c");
	for (i = 0; i < G_N_ELEMENTS (cases); i++) {
		g_autofree char *line = launch (cases[i].exec, files, cases[i].flags, FALSE, cases[i].lines);

		g_assert_cmpstr (line, ==, cases[i].recorded);
	}

	/* One copy for each local file. They write in any order. */
	recorded = launch ("%f", files, 0, FALSE, 2);
	g_assert_nonnull (strstr (recorded, "/tmp/it's\n"));
	g_assert_nonnull (strstr (recorded, "/tmp/b c\n"));
	g_assert_cmpuint (strlen (recorded), ==, strlen ("/tmp/it's\n/tmp/b c\n"));
}

static void
test_launch_environment (void)
{
	g_autofree char *display = gdk_screen_make_display_name (gdk_screen_get_default ());
	g_autofree char *display_line = g_strdup_printf ("DISPLAY=%s", display);
	g_autofree char *recorded = NULL;
	g_auto(GStrv) lines = NULL;
	g_auto(GStrv) environment = NULL;
	gboolean startup_id = FALSE;
	gsize i;

	g_setenv ("DISPLAY_MANAGER", "gdm", TRUE);
	g_setenv ("DESKTOP_STARTUP_ID_FILE", "file", TRUE);
	environment = g_get_environ ();
	recorded = launch ("environment", NULL, 0, TRUE, g_strv_length (environment));
	lines = g_strsplit (recorded, "\n", -1);
	for (i = 0; lines[i] != NULL; i++)
		startup_id = startup_id || g_str_has_prefix (lines[i], "DESKTOP_STARTUP_ID=");

	g_assert_true (startup_id);
	g_assert_true (g_strv_contains ((const char * const *) lines, display_line));
	g_assert_true (g_strv_contains ((const char * const *) lines, "DISPLAY_MANAGER=gdm"));
	g_assert_true (g_strv_contains ((const char * const *) lines, "DESKTOP_STARTUP_ID_FILE=file"));
}

static void
test_launch_errors (void)
{
	const struct {
		const char *text;
		int         code;
	} cases[] = {
		{"Type=Directory\n", GNOME_DESKTOP_ITEM_ERROR_NOT_LAUNCHABLE},
		{"Type=Application\n", GNOME_DESKTOP_ITEM_ERROR_NO_EXEC_STRING},
		{"Type=Application\nExec= & \n", GNOME_DESKTOP_ITEM_ERROR_BAD_EXEC_STRING},
		{"Type=Link\n", GNOME_DESKTOP_ITEM_ERROR_NO_URL},
	};
	gsize i;

	for (i = 0; i < G_N_ELEMENTS (cases); i++) {
		g_autofree char *text = g_strconcat ("[Desktop Entry]\nEncoding=UTF-8\nName=A\n", cases[i].text, NULL);
		g_autoptr(GError) error = NULL;
		GnomeDesktopItem *item = parse (text);

		g_assert_cmpint (gnome_desktop_item_launch (item, NULL, 0, &error), ==, -1);
		g_assert_error (error, GNOME_DESKTOP_ITEM_ERROR, cases[i].code);
		gnome_desktop_item_unref (item);
	}
}

static void
test_file_status (void)
{
	g_autofree char *path = path_in_directory ("status.desktop");
	GnomeDesktopItem *item;

	g_file_set_contents (path, "[Desktop Entry]\nEncoding=UTF-8\nName=A\n", -1, NULL);
	item = gnome_desktop_item_new_from_file (path, 0, NULL);
	g_assert_cmpint (gnome_desktop_item_get_file_status (item), ==, GNOME_DESKTOP_ITEM_UNCHANGED);
	g_unlink (path);
	g_assert_cmpint (gnome_desktop_item_get_file_status (item), ==, GNOME_DESKTOP_ITEM_DISAPPEARED);
	gnome_desktop_item_unref (item);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("desktop-item", argc, argv);
	const char *remove[] = {"rm", "-r", NULL, NULL};
	int result;

	directory = g_dir_make_tmp ("desktop-item-XXXXXX", NULL);
	g_test_add_func ("/desktop-item/round-trip", test_round_trip);
	g_test_add_func ("/desktop-item/repeated-keys", test_repeated_keys);
	g_test_add_func ("/desktop-item/length-of-string", test_length_of_string);
	g_test_add_func ("/desktop-item/unknown-encoding", test_unknown_encoding);
	g_test_add_func ("/desktop-item/long-values", test_long_values);
	g_test_add_func ("/desktop-item/carriage-returns", test_carriage_returns);
	g_test_add_func ("/desktop-item/space-around-equals-sign", test_space_around_equals_sign);
	g_test_add_func ("/desktop-item/missing-name", test_missing_name);
	g_test_add_func ("/desktop-item/languages", test_languages);
	g_test_add_func ("/desktop-item/write-error", test_write_error);
	g_test_add_func ("/desktop-item/read-error", test_read_error);
	g_test_add_func ("/desktop-item/sort-order", test_sort_order);
	g_test_add_func ("/desktop-item/exists", test_exists);
	g_test_add_func ("/desktop-item/launch-arguments", test_launch_arguments);
	g_test_add_func ("/desktop-item/launch-environment", test_launch_environment);
	g_test_add_func ("/desktop-item/launch-errors", test_launch_errors);
	g_test_add_func ("/desktop-item/file-status", test_file_status);
	result = end_session (program);

	remove[2] = directory;
	g_spawn_sync (NULL, (char **) remove, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL, NULL, NULL);
	g_free (directory);
	return result;
}
