#include <config.h>
#include <gtk/gtk.h>
#include <glade/glade.h>
#include <libgnomevfs/gnome-vfs.h>
#include "fr-stock.h"
#include "utf8-fnmatch.h"
#include "file-utils.h"

GHashTable *programs_cache = NULL;

int
main (int argc, char **argv)
{
	GdkPixbuf *pix;
	char *glade_path;
	GladeXML *xml;

	gtk_init (&argc, &argv);
	g_assert (gnome_vfs_init ());

	/* Verify GResource-backed stock icons load cleanly */
	fr_stock_init ();
	pix = gdk_pixbuf_new_from_resource ("/org/gnome/file-roller/icons/file.png", NULL);
	g_assert (pix != NULL);
	g_object_unref (pix);
	pix = gdk_pixbuf_new_from_resource ("/org/gnome/file-roller/icons/folder.png", NULL);
	g_assert (pix != NULL);
	g_object_unref (pix);

	/* Verify utf8_fnmatch and file utilities */
	g_assert_cmpint (g_utf8_fnmatch ("*.tar.gz", "archive.tar.gz", 0), ==, 0);
	g_assert_cmpint (g_utf8_fnmatch ("*.zip", "archive.tar.gz", 0), !=, 0);
	g_assert_cmpstr (file_name_from_path ("/a/b/c.tar.gz"), ==, "c.tar.gz");

	/* Verify Glade UI loads cleanly */
	glade_path = g_build_filename (FR_SOURCE_DIR, "src", "file_roller.glade", NULL);
	xml = glade_xml_new (glade_path, NULL, NULL);
	g_assert (xml != NULL);
	g_object_unref (xml);
	g_free (glade_path);

	return 0;
}
