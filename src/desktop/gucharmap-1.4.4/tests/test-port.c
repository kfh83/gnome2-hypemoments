#include <config.h>
#include <string.h>
#include <gtk/gtk.h>
#include "gucharmap/gucharmap.h"

int
main (int argc, char **argv)
{
	GtkWidget *window;
	const gchar *name;
	GucharmapCodepointList *list;

	gtk_init (&argc, &argv);

	name = gucharmap_get_unicode_name ('A');
	g_assert_cmpstr (name, ==, "LATIN CAPITAL LETTER A");
	g_assert_cmpstr (gucharmap_get_unicode_category_name ('A'), !=, NULL);
	g_assert_cmpstr (gucharmap_unicode_get_script_for_char ('A'), ==, "Latin");

	list = gucharmap_script_codepoint_list_new ();
	g_assert (IS_GUCHARMAP_CODEPOINT_LIST (list));
	g_assert (gucharmap_script_codepoint_list_set_script (
			GUCHARMAP_SCRIPT_CODEPOINT_LIST (list), "Latin"));
	g_assert_cmpint (gucharmap_codepoint_list_get_last_index (list), >, 0);
	g_object_unref (list);

	window = gucharmap_window_new ();
	g_assert (IS_GUCHARMAP_WINDOW (window));
	gtk_widget_destroy (window);

	return 0;
}
