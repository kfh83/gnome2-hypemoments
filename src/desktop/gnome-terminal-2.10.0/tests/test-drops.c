#include "in-terminal.h"
#include <string.h>

/* Hands data to the terminal like a finished drop does. */
static void
drop (const char *type, guint info, const void *data, gsize length)
{
	GtkWidget *widget = terminal_screen_get_widget (first_screen ());
	GdkDragContext *context = gdk_drag_context_new ();
	GtkSelectionData selection = {
		.target = gdk_atom_intern (type, FALSE),
		.type = gdk_atom_intern (type, FALSE),
		.format = 8,
		.data = (guchar *) data,
		.length = (gint) length,
		.display = gtk_widget_get_display (widget),
	};

	g_signal_emit_by_name (widget, "drag_data_received", context, 0, 0, &selection, info, 0);
	g_object_unref (context);
}

static guint
info_of (const char *type)
{
	GtkTargetList *list = gtk_drag_dest_get_target_list (terminal_screen_get_widget (first_screen ()));
	guint info;

	g_assert_true (gtk_target_list_find (list, gdk_atom_intern (type, FALSE), &info));

	return info;
}

static void
wait_for_input (const char *expected)
{
	g_autofree char *text = NULL;

	WAIT_FOR ((g_free (text), text = home_file ("input")) && strchr (text, '\n'));
	g_assert_cmpstr (text, ==, expected);
}

static void
test_files (void)
{
	const char uris[] = "# a comment\r\nfile:///tmp/two%20words\r\nfile:///tmp/it's;true\r\nhttp://host/?a=1&b=2\r\n";

	run_main_loop (300);
	drop ("text/uri-list", info_of ("text/uri-list"), uris, strlen (uris));
	terminal_widget_write_data_to_child (terminal_screen_get_widget (first_screen ()), "\n", 1);
	wait_for_input ("'/tmp/two words' '/tmp/it'\\''s;true' 'http://host/?a=1&b=2' \n");
}

static void
test_link (void)
{
	g_autofree gunichar2 *text = g_utf8_to_utf16 ("http://host/a;b\nA title", -1, NULL, NULL, NULL);

	run_main_loop (300);
	drop ("text/x-moz-url", info_of ("text/x-moz-url"), text, strlen ("http://host/a;b\nA title") * 2);
	terminal_widget_write_data_to_child (terminal_screen_get_widget (first_screen ()), "\n", 1);
	wait_for_input ("'http://host/a;b' \n");
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	load_schemas ();

	ADD_TEST ("/drops/files", test_files, "--disable-factory -x sh -c 'rm -f ~/input; cat > ~/input'");
	ADD_TEST ("/drops/link", test_link, "--disable-factory -x sh -c 'rm -f ~/input; cat > ~/input'");

	return g_test_run ();
}
