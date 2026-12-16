#include <config.h>
#include <glib.h>
#include <gst/gst.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "rb-metadata.h"
#include "rb-player.h"

static gboolean
create_test_audio_file (const char *path, gboolean with_vorbis_tags)
{
	GstElement *pipeline;
	GstBus *bus;
	GstMessage *msg;
	char *desc;
	GError *err = NULL;
	gboolean ok = FALSE;

	if (with_vorbis_tags) {
		desc = g_strdup_printf (
			"audiotestsrc num-buffers=60 wave=sine freq=440 ! "
			"audio/x-raw,rate=44100,channels=1 ! "
			"audioconvert ! "
			"taginject tags=\"title=TestSong,artist=TestArtist,album=TestAlbum,genre=Rock,track-number=(uint)3\" ! "
			"vorbisenc ! oggmux ! filesink location=\"%s\"",
			path);
	} else {
		desc = g_strdup_printf (
			"audiotestsrc num-buffers=50 wave=sine freq=440 ! "
			"audio/x-raw,rate=44100,channels=1 ! "
			"audioconvert ! wavenc ! filesink location=\"%s\"",
			path);
	}

	pipeline = gst_parse_launch (desc, &err);
	g_free (desc);
	if (pipeline == NULL) {
		g_clear_error (&err);
		return FALSE;
	}

	gst_element_set_state (pipeline, GST_STATE_PLAYING);
	bus = gst_pipeline_get_bus (GST_PIPELINE (pipeline));
	msg = gst_bus_timed_pop_filtered (bus, 10 * GST_SECOND,
					  GST_MESSAGE_EOS | GST_MESSAGE_ERROR);
	if (msg != NULL) {
		ok = (GST_MESSAGE_TYPE (msg) == GST_MESSAGE_EOS);
		gst_message_unref (msg);
	}
	gst_object_unref (bus);
	gst_element_set_state (pipeline, GST_STATE_NULL);
	gst_object_unref (pipeline);
	return ok;
}

typedef struct {
	GMainLoop *loop;
	gboolean got_eos;
	gboolean got_error;
} PlayerTestState;

static void
on_eos (RBPlayer *player, gpointer user_data)
{
	PlayerTestState *st = user_data;
	st->got_eos = TRUE;
	g_main_loop_quit (st->loop);
}

static void
on_error (RBPlayer *player, GError *err, gpointer user_data)
{
	PlayerTestState *st = user_data;
	g_printerr ("RBPlayer error: %s\n", err ? err->message : "unknown");
	st->got_error = TRUE;
	g_main_loop_quit (st->loop);
}

static gboolean
on_timeout (gpointer user_data)
{
	PlayerTestState *st = user_data;
	g_main_loop_quit (st->loop);
	return FALSE;
}

int
main (int argc, char **argv)
{
	char *tmpdir;
	char *audio_path;
	char *text_path;
	char *audio_uri;
	char *text_uri;
	gboolean has_vorbis;
	RBMetaData *md;
	RBPlayer *player;
	GError *err = NULL;
	GValue val = G_VALUE_INIT;
	PlayerTestState st;
	guint timeout_id;

	gst_init (&argc, &argv);

	tmpdir = g_dir_make_tmp ("rb-test-XXXXXX", &err);
	g_assert_no_error (err);
	g_assert_nonnull (tmpdir);

	/* Prefer Ogg Vorbis with tags; fall back to WAV if vorbisenc/oggmux absent */
	audio_path = g_build_filename (tmpdir, "sample.ogg", NULL);
	has_vorbis = create_test_audio_file (audio_path, TRUE);
	if (!has_vorbis) {
		unlink (audio_path);
		g_free (audio_path);
		audio_path = g_build_filename (tmpdir, "sample.wav", NULL);
		g_assert_true (create_test_audio_file (audio_path, FALSE));
	}

	text_path = g_build_filename (tmpdir, "readme.txt", NULL);
	g_assert_true (g_file_set_contents (text_path, "not an audio file\n", -1, &err));
	g_assert_no_error (err);

	audio_uri = g_filename_to_uri (audio_path, NULL, &err);
	g_assert_no_error (err);
	text_uri = g_filename_to_uri (text_path, NULL, &err);
	g_assert_no_error (err);

	/* 1. Test RBMetaData on audio file */
	md = rb_metadata_new ();
	rb_metadata_load (md, audio_uri, &err);
	g_assert_no_error (err);
	g_assert_nonnull (rb_metadata_get_mime (md));
	g_assert_false (rb_metadata_can_save (md, rb_metadata_get_mime (md)));

	g_assert_true (rb_metadata_get (md, RB_METADATA_FIELD_DURATION, &val));
	g_assert_cmpint (g_value_get_long (&val), >=, 1);
	g_value_unset (&val);

	if (has_vorbis) {
		g_assert_true (rb_metadata_get (md, RB_METADATA_FIELD_TITLE, &val));
		g_assert_cmpstr (g_value_get_string (&val), ==, "TestSong");
		g_value_unset (&val);

		g_assert_true (rb_metadata_get (md, RB_METADATA_FIELD_ARTIST, &val));
		g_assert_cmpstr (g_value_get_string (&val), ==, "TestArtist");
		g_value_unset (&val);

		g_assert_true (rb_metadata_get (md, RB_METADATA_FIELD_ALBUM, &val));
		g_assert_cmpstr (g_value_get_string (&val), ==, "TestAlbum");
		g_value_unset (&val);

		g_assert_true (rb_metadata_get (md, RB_METADATA_FIELD_TRACK_NUMBER, &val));
		g_assert_cmpint (g_value_get_int (&val), ==, 3);
		g_value_unset (&val);
	}

	/* 2. Test RBMetaData ignores non-audio file */
	rb_metadata_load (md, text_uri, &err);
	g_clear_error (&err);
	g_assert_null (rb_metadata_get_mime (md));

	g_object_unref (md);

	/* 3. Test RBPlayer playback + EOS using fakesink */
	player = rb_player_new (&err);
	g_assert_no_error (err);
	g_assert_nonnull (player);

	rb_player_set_volume (player, 0.75f);
	g_assert_cmpfloat (rb_player_get_volume (player), ==, 0.75f);

	st.loop = g_main_loop_new (NULL, FALSE);
	st.got_eos = FALSE;
	st.got_error = FALSE;

	g_signal_connect (player, "eos", G_CALLBACK (on_eos), &st);
	g_signal_connect (player, "error", G_CALLBACK (on_error), &st);

	rb_player_open (player, audio_uri, &err);
	g_assert_no_error (err);
	g_assert_true (rb_player_opened (player));

	rb_player_set_replaygain (player, -3.0, 0.9, 0.0, 0.0);
	rb_player_play (player, &err);
	g_assert_no_error (err);
	g_assert_true (rb_player_playing (player));

	timeout_id = g_timeout_add_seconds (10, on_timeout, &st);
	g_main_loop_run (st.loop);
	g_source_remove (timeout_id);
	g_main_loop_unref (st.loop);

	g_assert_false (st.got_error);
	g_assert_true (st.got_eos);

	rb_player_close (player, &err);
	g_assert_no_error (err);
	g_assert_false (rb_player_opened (player));
	g_object_unref (player);

	unlink (audio_path);
	unlink (text_path);
	rmdir (tmpdir);
	g_free (audio_uri);
	g_free (text_uri);
	g_free (audio_path);
	g_free (text_path);
	g_free (tmpdir);

	return 0;
}
