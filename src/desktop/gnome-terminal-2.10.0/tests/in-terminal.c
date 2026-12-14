#include "in-terminal.h"
#include <glib/gstdio.h>
#include <stdlib.h>
#include <string.h>

int terminal_main (int argc, char **argv);

void
load_schemas (void)
{
	g_autofree char *option = g_strconcat ("--install-schema-file=", g_getenv ("TEST_SCHEMAS"), NULL);
	const char *command[] = { g_getenv ("TEST_GCONFTOOL"), option, NULL };
	int status;

	if (g_test_subprocess ())
		return;

	g_assert_true (g_spawn_sync (NULL, (char **) command, NULL, G_SPAWN_STDOUT_TO_DEV_NULL, NULL, NULL, NULL, NULL,
	                             &status, NULL));
	g_assert_cmpint (status, ==, 0);
}

void
run_main_loop (guint milliseconds)
{
	gint64 end = g_get_monotonic_time () + milliseconds * 1000;

	while (g_get_monotonic_time () < end) {
		while (g_main_context_iteration (NULL, FALSE))
			;
		g_usleep (2000);
	}
}

static int
compare_windows (gconstpointer a, gconstpointer b)
{
	return GPOINTER_TO_INT (g_object_get_data ((gpointer) a, "test-number")) -
	       GPOINTER_TO_INT (g_object_get_data ((gpointer) b, "test-number"));
}

GList *
terminal_windows (void)
{
	static gint32 last_number = 0;
	GList *all = gtk_window_list_toplevels ();
	GList *windows = NULL;

	for (GList *item = all; item; item = item->next) {
		if (!TERMINAL_IS_WINDOW (item->data))
			continue;
		if (!g_object_get_data (item->data, "test-number"))
			g_object_set_data (item->data, "test-number", GINT_TO_POINTER (++last_number));
		windows = g_list_insert_sorted (windows, item->data, compare_windows);
	}
	g_list_free (all);

	return windows;
}

guint
count_windows (void)
{
	g_autoptr (GList) windows = terminal_windows ();

	return g_list_length (windows);
}

TerminalWindow *
first_window (void)
{
	g_autoptr (GList) windows = terminal_windows ();

	return windows ? windows->data : NULL;
}

TerminalScreen *
first_screen (void)
{
	TerminalWindow *window = first_window ();

	return window ? terminal_window_get_active (window) : NULL;
}

char *
screen_text (void)
{
	return vte_terminal_get_text (VTE_TERMINAL (terminal_screen_get_widget (first_screen ())), NULL, NULL, NULL);
}

gboolean
screen_has (const char *text)
{
	g_autofree char *all = screen_text ();

	return strstr (all, text) != NULL;
}

char *
home_file (const char *name)
{
	g_autofree char *path = g_build_filename (g_get_home_dir (), name, NULL);
	char *text = NULL;
	gsize length = 0;

	if (g_file_get_contents (path, &text, &length, NULL) && length > 0)
		return text;

	g_free (text);
	return NULL;
}

GtkWidget *
find_dialog (const char *title)
{
	GList *all = gtk_window_list_toplevels ();
	GtkWidget *found = NULL;

	for (GList *item = all; item; item = item->next) {
		const char *item_title = gtk_window_get_title (item->data);

		if (item_title && g_str_equal (item_title, title) && gtk_widget_get_visible (item->data))
			found = item->data;
	}
	g_list_free (all);

	return found;
}

typedef struct {
	const char *label;
	GtkWidget *found;
} Search;

static void
find_named (GtkWidget *widget, gpointer data)
{
	Search *search = data;

	if (g_str_equal (gtk_widget_get_name (widget), search->label))
		search->found = widget;
	if (GTK_IS_CONTAINER (widget))
		gtk_container_forall (GTK_CONTAINER (widget), find_named, data);
}

GtkWidget *
find_glade_widget (GtkWidget *dialog, const char *name)
{
	Search search = { name, NULL };

	find_named (dialog, &search);
	g_assert_nonnull (search.found);

	return search.found;
}

static void
find_item (GtkWidget *widget, gpointer data)
{
	Search *search = data;

	if (GTK_IS_MENU_ITEM (widget)) {
		const char *label = gtk_menu_item_get_label (GTK_MENU_ITEM (widget));
		GtkWidget *menu = gtk_menu_item_get_submenu (GTK_MENU_ITEM (widget));

		if (label && g_str_equal (label, search->label))
			search->found = widget;
		if (menu)
			gtk_container_forall (GTK_CONTAINER (menu), find_item, data);
	} else if (GTK_IS_CONTAINER (widget)) {
		gtk_container_forall (GTK_CONTAINER (widget), find_item, data);
	}
}

static GtkWidget *
menu_item_below (GtkWidget *widget, const char *label)
{
	Search search = { label, NULL };

	gtk_container_forall (GTK_CONTAINER (widget), find_item, &search);
	if (!search.found)
		g_error ("There is no menu item %s", label);

	return search.found;
}

void
choose_menu_item (TerminalWindow *window, const char *label, const char *label_in_submenu)
{
	GtkWidget *item = menu_item_below (GTK_WIDGET (window), label);

	if (label_in_submenu)
		item = menu_item_below (gtk_menu_item_get_submenu (GTK_MENU_ITEM (item)), label_in_submenu);
	gtk_menu_item_activate (GTK_MENU_ITEM (item));
}

static gboolean
start_test (gpointer data)
{
	const TerminalTest *test = data;

	WAIT_FOR (first_window () && gtk_widget_get_mapped (GTK_WIDGET (first_window ())));
	test->test ();
	/* The terminal would run on for as long as it has windows. */
	exit (0);

	return G_SOURCE_REMOVE;
}

void
run_terminal_test (gconstpointer data)
{
	const TerminalTest *test = data;
	g_autofree char *line = NULL;
	g_auto (GStrv) argv = NULL;
	g_autoptr (GError) error = NULL;
	int argc;

	if (!g_test_subprocess ()) {
		g_test_trap_subprocess (NULL, 60 * G_USEC_PER_SEC, G_TEST_SUBPROCESS_INHERIT_STDERR);
		g_test_trap_assert_passed ();
		return;
	}

	line = g_strconcat ("gnome-terminal ", test->arguments, NULL);
	g_shell_parse_argv (line, &argc, &argv, &error);
	g_assert_no_error (error);
	g_assert_cmpint (g_chdir (g_get_home_dir ()), ==, 0);

	g_timeout_add (10, start_test, (gpointer) data);
	terminal_main (argc, g_memdup2 (argv, (argc + 1) * sizeof *argv));
	g_assert_not_reached ();
}
