#include <string.h>
#include <libgnomevfs/gnome-vfs-utils.h>
#include "session.h"

static char *image, *launcher;

static void
drop (GtkWidget *widget, const char *path)
{
	g_autofree char *uri = gnome_vfs_get_uri_from_local_path (path);
	g_autofree char *text = g_strconcat (uri, "\r\n", NULL);
	GtkSelectionData data = { .data = (guchar *) text, .length = strlen (text), .format = 8 };
	GdkDragContext *context = gdk_drag_context_new ();

	g_signal_emit_by_name (widget, "drag_data_received", context, 0, 0, &data, 0, GDK_CURRENT_TIME);
	g_object_unref (context);
}

/* What the widget gives to the place where it is dropped */
static char *
drag (GtkWidget *widget)
{
	GtkSelectionData data = { .target = gdk_atom_intern ("text/uri-list", FALSE) };
	GdkDragContext *context = gdk_drag_context_new ();
	char *text;

	g_signal_emit_by_name (widget, "drag_data_get", context, &data, 0, GDK_CURRENT_TIME);
	g_object_unref (context);
	text = g_strdup ((const char *) data.data);
	g_free (data.data);
	return text;
}

static void
test_file_entry (void)
{
	GtkWidget *entry = g_object_ref_sink (gnome_file_entry_new (NULL, "Files"));
	g_autofree char *path = NULL;

	drop (entry, image);
	path = gnome_file_entry_get_full_path (GNOME_FILE_ENTRY (entry), TRUE);
	g_assert_cmpstr (path, ==, image);
	gtk_widget_destroy (entry);
	g_object_unref (entry);
}

static void
test_icon_entry (void)
{
	GtkWidget *entry = g_object_ref_sink (gnome_icon_entry_new (NULL, "Icons")), *button;
	g_autofree char *path = NULL, *text = NULL, *uri = gnome_vfs_get_uri_from_local_path (image);
	g_autofree char *expected = g_strconcat (uri, "\r\n", NULL);
	GList *children;

	button = gnome_icon_entry_pick_dialog (GNOME_ICON_ENTRY (entry));
	g_assert_null (button);
	children = gtk_container_get_children (GTK_CONTAINER (entry));
	button = gtk_bin_get_child (GTK_BIN (children->data));
	g_list_free (children);
	g_assert_true (GTK_IS_BUTTON (button));

	drop (button, image);
	path = gnome_icon_entry_get_filename (GNOME_ICON_ENTRY (entry));
	g_assert_cmpstr (path, ==, image);

	/* The address is escaped. */
	text = drag (button);
	g_assert_cmpstr (text, ==, expected);

	/* A launcher gives its icon. */
	gnome_icon_entry_set_filename (GNOME_ICON_ENTRY (entry), NULL);
	g_assert_null (gnome_icon_entry_get_filename (GNOME_ICON_ENTRY (entry)));
	drop (button, launcher);
	g_free (path);
	path = gnome_icon_entry_get_filename (GNOME_ICON_ENTRY (entry));
	g_assert_cmpstr (path, ==, image);

	gtk_widget_destroy (entry);
	g_object_unref (entry);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("test-drop", argc, argv);
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 16, 16);
	g_autofree char *text = NULL;
	int result;

	image = g_build_filename (g_get_home_dir (), "100% an image.png", NULL);
	gdk_pixbuf_fill (pixbuf, 0);
	g_assert_true (gdk_pixbuf_save (pixbuf, image, "png", NULL, NULL));
	g_object_unref (pixbuf);
	launcher = g_build_filename (g_get_home_dir (), "program.desktop", NULL);
	text = g_strdup_printf ("[Desktop Entry]\nType=Application\nIcon=%s\n", image);
	g_assert_true (g_file_set_contents (launcher, text, -1, NULL));

	g_test_add_func ("/drop/file-entry", test_file_entry);
	g_test_add_func ("/drop/icon-entry", test_icon_entry);
	result = end_session (program);
	g_free (image);
	g_free (launcher);
	return result;
}
