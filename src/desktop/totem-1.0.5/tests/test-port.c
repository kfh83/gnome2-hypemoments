#include <config.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <gst/gst.h>
#include <libgnomevfs/gnome-vfs.h>
#include <string.h>
#include <unistd.h>
#include "totem-pl-parser.h"
#include "totem-pl-parser-builtins.h"
#include "bacon-video-widget.h"

static void
on_entry (TotemPlParser *parser, const char *uri, const char *title,
	  const char *genre, gpointer user_data)
{
	GPtrArray *entries = user_data;
	g_ptr_array_add (entries, g_strdup (uri));
}

int
main (int argc, char **argv)
{
	TotemPlParser *parser;
	GPtrArray *entries;
	char *cwd;
	char *pls_path;
	char *pls_uri;
	GError *err = NULL;
	TotemPlParserResult res;
	GtkWidget *bvw;
	char *backend;

	gtk_init (&argc, &argv);
	g_assert_true (gnome_vfs_init ());
	bacon_video_widget_init_backend (&argc, &argv);

	/* Exercise TotemPlParser GTypes and M3U parsing on a local file */
	g_assert_cmpuint (TOTEM_TYPE_PL_PARSER, !=, 0);
	g_assert_cmpuint (TOTEM_TYPE_PL_PARSER_RESULT, !=, 0);
	g_assert_cmpuint (TOTEM_TYPE_PL_PARSER_TYPE, !=, 0);

	cwd = g_get_current_dir ();
	pls_path = g_build_filename (cwd, "test.m3u", NULL);
	g_free (cwd);
	g_assert_true (g_file_set_contents (pls_path,
		"#EXTM3U\n#EXTINF:10,Sample One\nfile:///tmp/one.ogg\nfile:///tmp/two.ogg\n",
		-1, &err));
	g_assert_no_error (err);

	pls_uri = g_filename_to_uri (pls_path, NULL, &err);
	g_assert_no_error (err);

	parser = totem_pl_parser_new ();
	entries = g_ptr_array_new_with_free_func (g_free);
	g_signal_connect (parser, "entry", G_CALLBACK (on_entry), entries);
	res = totem_pl_parser_parse (parser, pls_uri, FALSE);
	g_assert_cmpint (res, ==, TOTEM_PL_PARSER_RESULT_SUCCESS);
	g_assert_cmpuint (entries->len, ==, 2);
	g_assert_cmpstr (entries->pdata[0], ==, "file:///tmp/one.ogg");
	g_assert_cmpstr (entries->pdata[1], ==, "file:///tmp/two.ogg");

	g_ptr_array_unref (entries);
	g_object_unref (parser);
	g_free (pls_uri);
	unlink (pls_path);
	g_free (pls_path);

	/* Exercise GStreamer 1.0 BaconVideoWidget creation and teardown */
	backend = bacon_video_widget_get_backend_name (NULL);
	g_assert_nonnull (backend);
	g_assert_true (strstr (backend, "GStreamer") != NULL);
	g_free (backend);

	bvw = bacon_video_widget_new (-1, -1, BVW_USE_TYPE_METADATA, &err);
	g_assert_no_error (err);
	g_assert_nonnull (bvw);
	g_object_ref_sink (bvw);
	gtk_object_destroy (GTK_OBJECT (bvw));
	g_object_unref (bvw);

	gnome_vfs_shutdown ();

	return 0;
}
