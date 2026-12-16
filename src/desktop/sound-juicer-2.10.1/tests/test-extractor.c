#include <config.h>
#include <glib.h>
#include <gst/gst.h>
#include <sys/stat.h>
#include <unistd.h>

#include "sj-extractor.h"
#include "sj-structures.h"
#include "sj-genres.h"

typedef struct {
  GMainLoop *loop;
  gboolean completed;
  gboolean errored;
} ExtractState;

static void
on_completion (SjExtractor *extractor, gpointer user_data)
{
  ExtractState *st = user_data;
  st->completed = TRUE;
  g_main_loop_quit (st->loop);
}

static void
on_error (SjExtractor *extractor, GError *err, gpointer user_data)
{
  ExtractState *st = user_data;
  g_printerr ("SjExtractor error: %s\n", err ? err->message : "unknown");
  st->errored = TRUE;
  g_main_loop_quit (st->loop);
}

static gboolean
on_timeout (gpointer user_data)
{
  ExtractState *st = user_data;
  g_main_loop_quit (st->loop);
  return FALSE;
}

int
main (int argc, char **argv)
{
  SjExtractor *extractor;
  AlbumDetails album = { 0 };
  TrackDetails track = { 0 };
  ExtractState st;
  char *tmpdir;
  char *out_path;
  GError *err = NULL;
  struct stat sb;
  guint tid;

  gst_init (&argc, &argv);

  tmpdir = g_dir_make_tmp ("sj-test-XXXXXX", &err);
  g_assert_no_error (err);
  out_path = g_build_filename (tmpdir, "track01.wav", NULL);

  album.title = "Test Album";
  album.artist = "Test Artist";
  album.number = 1;

  track.album = &album;
  track.number = 1;
  track.title = "Test Track";
  track.artist = "Test Artist";
  track.duration = 1;
  track.genre = LAST_GENRE;

  extractor = SJ_EXTRACTOR (sj_extractor_new ());
  g_assert_nonnull (extractor);
  /* Explicitly clear profile so default wavenc fallback is used without needing GConf daemon */
  g_object_set (extractor, "profile", NULL, NULL);

  st.loop = g_main_loop_new (NULL, FALSE);
  st.completed = FALSE;
  st.errored = FALSE;

  g_signal_connect (extractor, "completion", G_CALLBACK (on_completion), &st);
  g_signal_connect (extractor, "error", G_CALLBACK (on_error), &st);

  sj_extractor_extract_track (extractor, &track, out_path, &err);
  g_assert_no_error (err);

  tid = g_timeout_add_seconds (10, on_timeout, &st);
  g_main_loop_run (st.loop);
  g_source_remove (tid);
  g_main_loop_unref (st.loop);

  g_assert_false (st.errored);
  g_assert_true (st.completed);
  g_assert_cmpint (stat (out_path, &sb), ==, 0);
  g_assert_cmpint (sb.st_size, >, 1000);

  g_object_unref (extractor);
  unlink (out_path);
  rmdir (tmpdir);
  g_free (out_path);
  g_free (tmpdir);

  return 0;
}
