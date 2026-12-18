#include <config.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <libgnomevfs/gnome-vfs.h>

#include "rb-playlist.h"

typedef struct {
	int   count;
	char *uri;
	char *title;
} Entries;

static void
entry_cb (RBPlaylist *playlist, const char *uri, const char *title,
	  const char *genre, Entries *entries)
{
	entries->count++;
	g_free (entries->uri);
	g_free (entries->title);
	entries->uri = g_strdup (uri);
	entries->title = g_strdup (title);
}

static void
parse (const char *name, const char *contents, Entries *entries)
{
	RBPlaylist *playlist;
	char *dir, *path, *uri;
	GError *error = NULL;

	dir = g_dir_make_tmp ("rb-playlist-XXXXXX", &error);
	g_assert_no_error (error);
	path = g_build_filename (dir, name, NULL);
	g_file_set_contents (path, contents, -1, &error);
	g_assert_no_error (error);
	uri = g_filename_to_uri (path, NULL, &error);
	g_assert_no_error (error);

	playlist = rb_playlist_new ();
	g_signal_connect (playlist, "entry", G_CALLBACK (entry_cb), entries);
	rb_playlist_parse (playlist, uri);
	g_object_unref (playlist);

	g_unlink (path);
	g_rmdir (dir);
	g_free (uri);
	g_free (path);
	g_free (dir);
}

/* A playlist whose XML is cut off still gives the entries read so far. */
static void
test_asx_truncated (void)
{
	Entries entries = { 0, NULL, NULL };

	parse ("list.asx",
	       "<asx version=\"3.0\">\n"
	       "<entry><title>One</title><ref href=\"http://example.invalid/one.mp3\"/></entry>\n"
	       "<entry><title>Two</title>",
	       &entries);

	g_assert_cmpint (entries.count, ==, 1);
	g_assert_cmpstr (entries.uri, ==, "http://example.invalid/one.mp3");
	g_assert_cmpstr (entries.title, ==, "One");

	g_free (entries.uri);
	g_free (entries.title);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	gnome_vfs_init ();

	g_test_add_func ("/playlist/asx/truncated", test_asx_truncated);

	return g_test_run ();
}
