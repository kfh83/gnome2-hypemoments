/* The window with hints */
#include "session.h"

#include <glib/gstdio.h>
#include <libgnomeui/gnome-hint.h>

static char *
write_hints (const char *text)
{
	char *path = NULL;
	int file = g_file_open_tmp ("hints-XXXXXX", &path, NULL);

	g_assert_cmpint (file, >=, 0);
	g_close (file, NULL);
	g_file_set_contents (path, text, -1, NULL);
	return path;
}

static GtkWidget *
hint_window (const char *text)
{
	g_autofree char *path = write_hints (text);
	GtkWidget *window = gnome_hint_new (path, "Hints", NULL, NULL, "/apps/hint-test/startup");

	g_unlink (path);
	return window;
}

static GtkWidget *
find_canvas (GtkWidget *widget)
{
	g_autoptr(GList) children = NULL;
	GtkWidget *canvas = NULL;
	GList *l;

	if (GNOME_IS_CANVAS (widget))
		return widget;
	if (!GTK_IS_CONTAINER (widget))
		return NULL;
	children = gtk_container_get_children (GTK_CONTAINER (widget));
	for (l = children; l != NULL && canvas == NULL; l = l->next)
		canvas = find_canvas (l->data);
	return canvas;
}

/* The hint on the canvas */
static char *
shown_hint (GtkWidget *window)
{
	GnomeCanvasGroup *root = gnome_canvas_root (GNOME_CANVAS (find_canvas (window)));
	char *text = NULL;
	GList *l;

	for (l = root->item_list; l != NULL && text == NULL; l = l->next)
		if (GNOME_IS_CANVAS_RICH_TEXT (l->data))
			g_object_get (l->data, "text", &text, NULL);
	g_assert_nonnull (text);
	return text;
}

static void
test_windows (void)
{
	int i;

	/* Each window has its own hints. */
	for (i = 0; i < 20; i++) {
		g_autofree char *first = NULL;
		g_autofree char *next = NULL;
		g_autofree char *previous = NULL;
		GtkWidget *window = hint_window ("<Hints><Hint><Content>One</Content></Hint><Hint><Content>Two</Content></Hint></Hints>");

		g_assert_nonnull (window);
		gtk_widget_show_all (window);
		run_pending ();
		first = shown_hint (window);
		gtk_dialog_response (GTK_DIALOG (window), 1);
		run_pending ();
		next = shown_hint (window);
		g_assert_cmpstr (next, !=, first);
		gtk_dialog_response (GTK_DIALOG (window), 2);
		run_pending ();
		previous = shown_hint (window);
		g_assert_cmpstr (previous, ==, first);
		gtk_dialog_response (GTK_DIALOG (window), GTK_RESPONSE_OK);
	}
}

static void
test_no_hints (void)
{
	g_assert_null (hint_window ("<Hints/>"));
	g_assert_null (gnome_hint_new ("/no/such/file", "Hints", NULL, NULL, "/apps/hint-test/startup"));
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("hint", argc, argv);

	g_test_add_func ("/hint/windows", test_windows);
	g_test_add_func ("/hint/no-hints", test_no_hints);
	return end_session (program);
}
