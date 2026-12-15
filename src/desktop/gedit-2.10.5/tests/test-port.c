#include <config.h>
#include <string.h>
#include <gtk/gtk.h>
#include <glade/glade.h>
#include "gedit-encodings.h"
#include "gedit-convert.h"
#include "gedit-metadata-manager.h"

int
main (int argc, char **argv)
{
	const GeditEncoding *utf8;
	const GeditEncoding *latin1;
	const GeditEncoding *enc;
	const char *folder;
	char *gnome2_dir;
	char *meta_file;
	char *val;
	char *glade_path;
	GladeXML *xml;
	GError *error = NULL;
	gchar *converted;
	gchar *roundtrip;
	gsize len = 0;

	folder = g_getenv ("TEST_FOLDER");
	g_assert (folder != NULL);
	g_setenv ("HOME", folder, TRUE);

	gnome2_dir = g_build_filename (folder, ".gnome2", NULL);
	g_assert_cmpint (g_mkdir_with_parents (gnome2_dir, 0700), ==, 0);
	g_free (gnome2_dir);

	gtk_init (&argc, &argv);

	/* Verify encodings and conversion */
	utf8 = gedit_encoding_get_utf8 ();
	g_assert (utf8 != NULL);
	g_assert_cmpstr (gedit_encoding_get_charset (utf8), ==, "UTF-8");

	latin1 = gedit_encoding_get_from_charset ("ISO-8859-1");
	g_assert (latin1 != NULL);

	enc = latin1;
	converted = gedit_convert_to_utf8 ("caf\xe9", 4, &enc, &error);
	g_assert_no_error (error);
	g_assert (converted != NULL);
	g_assert (g_utf8_validate (converted, -1, NULL));
	g_assert_cmpstr (converted, ==, "caf\xc3\xa9");

	roundtrip = gedit_convert_from_utf8 (converted, strlen (converted), latin1, &len, &error);
	g_assert_no_error (error);
	g_assert (roundtrip != NULL);
	g_assert_cmpuint (len, ==, 4);
	g_assert_cmpint (memcmp (roundtrip, "caf\xe9", 4), ==, 0);
	g_free (roundtrip);
	g_free (converted);

	/* Verify metadata manager round-trip in isolated temp folder */
	meta_file = g_build_filename (folder, ".gnome2", "gedit-metadata.xml", NULL);
	gedit_metadata_manager_set ("file:///tmp/test.txt", "position", "42");
	val = gedit_metadata_manager_get ("file:///tmp/test.txt", "position");
	g_assert_cmpstr (val, ==, "42");
	g_free (val);
	gedit_metadata_manager_shutdown ();

	g_assert (g_file_test (meta_file, G_FILE_TEST_EXISTS));
	val = gedit_metadata_manager_get ("file:///tmp/test.txt", "position");
	g_assert_cmpstr (val, ==, "42");
	g_free (val);
	gedit_metadata_manager_shutdown ();
	g_free (meta_file);

	/* Verify Glade dialogs load cleanly */
	glade_path = g_build_filename (GEDIT_SOURCE_DIR, "gedit", "dialogs", "goto-line.glade2", NULL);
	xml = glade_xml_new (glade_path, NULL, NULL);
	g_assert (xml != NULL);
	g_object_unref (xml);
	g_free (glade_path);

	return 0;
}
