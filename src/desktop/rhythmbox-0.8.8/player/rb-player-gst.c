/*
 *  arch-tag: Implementation of GStreamer 1.0 playback backend
 *
 *  Copyright (C) 2003 Jorn Baayen <jorn@nl.linux.org>
 *  Copyright (C) 2003,2004 Colin Walters <walters@debian.org>
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 */

#include <config.h>
#include <gdk/gdk.h>
#include <gst/gst.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <libgnome/gnome-i18n.h>

#include "rb-debug.h"
#include "rb-player.h"
#include "rb-marshal.h"

static void rb_player_class_init (gpointer g_class, gpointer class_data);
static void rb_player_init (GTypeInstance *instance, gpointer g_class);
static void rb_player_finalize (GObject *object);

struct RBPlayerPrivate
{
	char *uri;

	GstElement *playbin;
	guint bus_watch_id;

	gboolean iradio_mode;
	gboolean playing;
	gboolean buffering;

	float cur_volume;
	double replaygain_scale;

	guint tick_timeout_id;
};

typedef enum
{
	EOS,
	INFO,
	BUFFERING_BEGIN,
	BUFFERING_END,
	BUFFERING_PROGRESS,
	ERROR,
	TICK,
	LAST_SIGNAL
} RBPlayerSignalType;

static guint rb_player_signals[LAST_SIGNAL] = { 0 };
static GObjectClass *parent_class = NULL;

static void rb_player_gst_free_pipeline (RBPlayer *player);
static void rb_player_apply_volume (RBPlayer *mp);

GType
rb_player_get_type (void)
{
	static gsize type = 0;

	if (g_once_init_enter (&type)) {
		static const GTypeInfo our_info =
		{
			sizeof (RBPlayerClass),
			NULL,
			NULL,
			rb_player_class_init,
			NULL,
			NULL,
			sizeof (RBPlayer),
			0,
			rb_player_init,
			NULL
		};

		GType t = g_type_register_static (G_TYPE_OBJECT,
						  "RBPlayer",
						  &our_info, 0);
		g_once_init_leave (&type, t);
	}

	return (GType) type;
}

static void
rb_player_class_init (gpointer g_class, gpointer class_data)
{
	RBPlayerClass *klass = g_class;
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	parent_class = g_type_class_peek_parent (klass);

	object_class->finalize = rb_player_finalize;

	rb_player_signals[EOS] =
		g_signal_new ("eos",
			      G_OBJECT_CLASS_TYPE (object_class),
			      G_SIGNAL_RUN_LAST,
			      G_STRUCT_OFFSET (RBPlayerClass, eos),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__VOID,
			      G_TYPE_NONE,
			      0);
	rb_player_signals[INFO] =
		g_signal_new ("info",
			      G_OBJECT_CLASS_TYPE (object_class),
			      G_SIGNAL_RUN_LAST,
			      G_STRUCT_OFFSET (RBPlayerClass, info),
			      NULL, NULL,
			      rb_marshal_VOID__INT_POINTER,
			      G_TYPE_NONE,
			      2, G_TYPE_INT, G_TYPE_POINTER);
	rb_player_signals[BUFFERING_BEGIN] =
		g_signal_new ("buffering_begin",
			      G_OBJECT_CLASS_TYPE (object_class),
			      G_SIGNAL_RUN_LAST,
			      G_STRUCT_OFFSET (RBPlayerClass, buffering_begin),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__VOID,
			      G_TYPE_NONE,
			      0);
	rb_player_signals[BUFFERING_END] =
		g_signal_new ("buffering_end",
			      G_OBJECT_CLASS_TYPE (object_class),
			      G_SIGNAL_RUN_LAST,
			      G_STRUCT_OFFSET (RBPlayerClass, buffering_end),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__VOID,
			      G_TYPE_NONE,
			      0);
	rb_player_signals[BUFFERING_PROGRESS] =
		g_signal_new ("buffering_progress",
			      G_OBJECT_CLASS_TYPE (object_class),
			      G_SIGNAL_RUN_LAST,
			      G_STRUCT_OFFSET (RBPlayerClass, buffering_progress),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__INT,
			      G_TYPE_NONE,
			      1,
			      G_TYPE_INT);
	rb_player_signals[ERROR] =
		g_signal_new ("error",
			      G_OBJECT_CLASS_TYPE (object_class),
			      G_SIGNAL_RUN_LAST,
			      G_STRUCT_OFFSET (RBPlayerClass, error),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__POINTER,
			      G_TYPE_NONE,
			      1,
			      G_TYPE_POINTER);
	rb_player_signals[TICK] =
		g_signal_new ("tick",
			      G_OBJECT_CLASS_TYPE (object_class),
			      G_SIGNAL_RUN_LAST,
			      G_STRUCT_OFFSET (RBPlayerClass, tick),
			      NULL, NULL,
			      g_cclosure_marshal_VOID__LONG,
			      G_TYPE_NONE,
			      1,
			      G_TYPE_LONG);
}

static gboolean
tick_timeout (RBPlayer *mp)
{
	if (!mp->priv->playing)
		return TRUE;

	g_signal_emit (G_OBJECT (mp), rb_player_signals[TICK], 0,
		       rb_player_get_time (mp));

	return TRUE;
}

static void
rb_player_init (GTypeInstance *instance, gpointer g_class)
{
	RBPlayer *mp = (RBPlayer *) instance;
	gint ms_period = 1000 / RB_PLAYER_TICK_HZ;

	mp->priv = g_new0 (RBPlayerPrivate, 1);
	mp->priv->cur_volume = 1.0f;
	mp->priv->replaygain_scale = 1.0;

	mp->priv->tick_timeout_id = g_timeout_add (ms_period, (GSourceFunc) tick_timeout, mp);
}

static void
rb_player_finalize (GObject *object)
{
	RBPlayer *mp = RB_PLAYER (object);

	if (mp->priv->tick_timeout_id != 0) {
		g_source_remove (mp->priv->tick_timeout_id);
		mp->priv->tick_timeout_id = 0;
	}

	rb_player_gst_free_pipeline (mp);

	g_free (mp->priv->uri);
	g_free (mp->priv);

	G_OBJECT_CLASS (parent_class)->finalize (object);
}

static void
rb_player_gst_free_pipeline (RBPlayer *player)
{
	if (player->priv->bus_watch_id != 0) {
		g_source_remove (player->priv->bus_watch_id);
		player->priv->bus_watch_id = 0;
	}

	if (player->priv->playbin != NULL) {
		gst_element_set_state (player->priv->playbin, GST_STATE_NULL);
		gst_object_unref (GST_OBJECT (player->priv->playbin));
		player->priv->playbin = NULL;
	}

	player->priv->buffering = FALSE;
}

static void
emit_string_tag (RBPlayer *mp, RBMetaDataField field, const char *str)
{
	GValue val = G_VALUE_INIT;

	if (str == NULL || *str == '\0')
		return;

	g_value_init (&val, G_TYPE_STRING);
	g_value_set_string (&val, str);
	g_signal_emit (G_OBJECT (mp), rb_player_signals[INFO], 0, field, &val);
	g_value_unset (&val);
}

static gboolean
rb_player_bus_cb (GstBus *bus, GstMessage *message, gpointer data)
{
	RBPlayer *mp = RB_PLAYER (data);

	switch (GST_MESSAGE_TYPE (message)) {
	case GST_MESSAGE_EOS:
		rb_debug ("caught eos on bus");
		g_object_ref (mp);
		g_signal_emit (G_OBJECT (mp), rb_player_signals[EOS], 0);
		g_object_unref (mp);
		break;

	case GST_MESSAGE_ERROR: {
		GError *gst_err = NULL;
		gchar *debug = NULL;
		GError *rb_err;

		gst_message_parse_error (message, &gst_err, &debug);
		rb_debug ("caught error on bus: %s (%s)",
			  gst_err ? gst_err->message : "unknown",
			  debug ? debug : "");

		rb_err = g_error_new_literal (RB_PLAYER_ERROR,
					      RB_PLAYER_ERROR_GENERAL,
					      gst_err ? gst_err->message : _("Playback error"));

		g_object_ref (mp);
		g_signal_emit (G_OBJECT (mp), rb_player_signals[ERROR], 0, rb_err);
		if (mp->priv->uri != NULL)
			rb_player_close (mp, NULL);
		g_object_unref (mp);

		g_error_free (rb_err);
		g_clear_error (&gst_err);
		g_free (debug);
		break;
	}

	case GST_MESSAGE_BUFFERING: {
		gint percent = 100;
		gst_message_parse_buffering (message, &percent);
		rb_debug ("buffering %d%%", percent);

		g_object_ref (mp);
		if (percent < 100) {
			if (!mp->priv->buffering) {
				mp->priv->buffering = TRUE;
				GDK_THREADS_ENTER ();
				g_signal_emit (G_OBJECT (mp), rb_player_signals[BUFFERING_BEGIN], 0);
				GDK_THREADS_LEAVE ();
			}
			if (mp->priv->playbin != NULL && mp->priv->playing)
				gst_element_set_state (mp->priv->playbin, GST_STATE_PAUSED);
			g_signal_emit (G_OBJECT (mp), rb_player_signals[BUFFERING_PROGRESS], 0, percent);
		} else {
			g_signal_emit (G_OBJECT (mp), rb_player_signals[BUFFERING_PROGRESS], 0, 100);
			if (mp->priv->buffering) {
				mp->priv->buffering = FALSE;
				GDK_THREADS_ENTER ();
				g_signal_emit (G_OBJECT (mp), rb_player_signals[BUFFERING_END], 0);
				GDK_THREADS_LEAVE ();
			}
			if (mp->priv->playbin != NULL && mp->priv->playing)
				gst_element_set_state (mp->priv->playbin, GST_STATE_PLAYING);
		}
		g_object_unref (mp);
		break;
	}

	case GST_MESSAGE_TAG: {
		GstTagList *tags = NULL;
		gchar *str = NULL;
		guint bitrate = 0;

		if (!mp->priv->iradio_mode)
			break;

		gst_message_parse_tag (message, &tags);
		if (tags == NULL)
			break;

		g_object_ref (mp);
		if (gst_tag_list_get_string (tags, GST_TAG_TITLE, &str)) {
			emit_string_tag (mp, RB_METADATA_FIELD_TITLE, str);
			g_free (str);
			str = NULL;
		}
		if (gst_tag_list_get_string (tags, GST_TAG_GENRE, &str)) {
			emit_string_tag (mp, RB_METADATA_FIELD_GENRE, str);
			g_free (str);
			str = NULL;
		}
		if (gst_tag_list_get_uint (tags, GST_TAG_BITRATE, &bitrate) && bitrate > 0) {
			GValue val = G_VALUE_INIT;
			g_value_init (&val, G_TYPE_INT);
			g_value_set_int (&val, (gint) (bitrate / 1000));
			g_signal_emit (G_OBJECT (mp), rb_player_signals[INFO], 0,
				       RB_METADATA_FIELD_BITRATE, &val);
			g_value_unset (&val);
		}
		g_object_unref (mp);
		gst_tag_list_unref (tags);
		break;
	}

	default:
		break;
	}

	return TRUE;
}

static void
rb_player_apply_volume (RBPlayer *mp)
{
	double vol;

	if (mp->priv->playbin == NULL)
		return;

	vol = (double) mp->priv->cur_volume * mp->priv->replaygain_scale;
	if (vol < 0.0)
		vol = 0.0;
	if (vol > 10.0)
		vol = 10.0;

	g_object_set (G_OBJECT (mp->priv->playbin), "volume", vol, NULL);
}

static gboolean
rb_player_construct (RBPlayer *mp,
		     const char *uri,
		     GError **error)
{
	GstElement *playbin;
	GstElement *vsink;
	GstBus *bus;
	const char *env_sink;
	char *gst_uri = NULL;

	playbin = gst_element_factory_make ("playbin", "playbin");
	if (playbin == NULL) {
		g_set_error (error,
			     RB_PLAYER_ERROR,
			     RB_PLAYER_ERROR_GENERAL,
			     _("Failed to create %s element; check your installation"),
			     "playbin");
		return FALSE;
	}

	/* Suppress embedded cover-art / video windows */
	vsink = gst_element_factory_make ("fakesink", "rb-video-fakesink");
	if (vsink != NULL)
		g_object_set (G_OBJECT (playbin), "video-sink", vsink, NULL);

	/* Allow tests to redirect audio output without touching host hardware */
	env_sink = g_getenv ("RB_PLAYER_AUDIO_SINK");
	if (env_sink != NULL && *env_sink != '\0') {
		GError *sink_err = NULL;
		GstElement *asink = gst_parse_bin_from_description (env_sink, TRUE, &sink_err);
		if (asink != NULL) {
			g_object_set (G_OBJECT (playbin), "audio-sink", asink, NULL);
		} else {
			g_warning ("Could not create RB_PLAYER_AUDIO_SINK '%s': %s",
				   env_sink, sink_err ? sink_err->message : "unknown");
			g_clear_error (&sink_err);
		}
	}

	if (g_str_has_prefix (uri, "audiocd://"))
		gst_uri = g_strconcat ("cdda://", uri + strlen ("audiocd://"), NULL);
	else
		gst_uri = g_strdup (uri);

	g_object_set (G_OBJECT (playbin), "uri", gst_uri, NULL);
	g_free (gst_uri);

	mp->priv->playbin = playbin;
	mp->priv->replaygain_scale = 1.0;
	rb_player_apply_volume (mp);

	bus = gst_pipeline_get_bus (GST_PIPELINE (playbin));
	mp->priv->bus_watch_id = gst_bus_add_watch (bus, rb_player_bus_cb, mp);
	gst_object_unref (bus);

	rb_debug ("GStreamer 1.0 playbin construction complete for %s", uri);
	return TRUE;
}

RBPlayer *
rb_player_new (GError **error)
{
	GstElementFactory *factory;

	factory = gst_element_factory_find ("playbin");
	if (factory == NULL) {
		g_set_error (error, RB_PLAYER_ERROR,
			     RB_PLAYER_ERROR_GENERAL,
			     "%s",
			     _("Couldn't find GStreamer playbin plugin. Check your GStreamer installation."));
		return NULL;
	}
	gst_object_unref (factory);

	return RB_PLAYER (g_object_new (RB_TYPE_PLAYER, NULL));
}

GQuark
rb_player_error_quark (void)
{
	static GQuark quark = 0;
	if (!quark)
		quark = g_quark_from_static_string ("rb_player_error");

	return quark;
}

static gboolean
rb_player_sync_pipeline (RBPlayer *mp, GError **error)
{
	GstState target;
	GstStateChangeReturn ret;

	if (mp->priv->playbin == NULL)
		return TRUE;

	target = mp->priv->playing ? GST_STATE_PLAYING : GST_STATE_PAUSED;
	rb_debug ("syncing pipeline to %s", mp->priv->playing ? "PLAYING" : "PAUSED");

	ret = gst_element_set_state (mp->priv->playbin, target);
	if (ret == GST_STATE_CHANGE_FAILURE) {
		g_set_error (error,
			     RB_PLAYER_ERROR,
			     RB_PLAYER_ERROR_GENERAL,
			     mp->priv->playing
				? _("Could not start pipeline playing")
				: _("Could not pause playback"));
		return FALSE;
	}

	return TRUE;
}

void
rb_player_open (RBPlayer *mp,
		const char *uri,
		GError **error)
{
	gboolean iradio_mode;

	g_return_if_fail (RB_IS_PLAYER (mp));

	rb_player_gst_free_pipeline (mp);

	g_free (mp->priv->uri);
	mp->priv->uri = NULL;

	if (uri == NULL) {
		mp->priv->playing = FALSE;
		return;
	}

	iradio_mode = g_str_has_prefix (uri, "http://") || g_str_has_prefix (uri, "https://");

	if (!rb_player_construct (mp, uri, error))
		return;

	mp->priv->iradio_mode = iradio_mode;
	mp->priv->uri = g_strdup (uri);

	if (!rb_player_sync_pipeline (mp, error))
		rb_player_close (mp, NULL);
}

void
rb_player_close (RBPlayer *mp, GError **error)
{
	g_return_if_fail (RB_IS_PLAYER (mp));

	mp->priv->playing = FALSE;

	g_free (mp->priv->uri);
	mp->priv->uri = NULL;

	rb_player_gst_free_pipeline (mp);
}

gboolean
rb_player_opened (RBPlayer *mp)
{
	g_return_val_if_fail (RB_IS_PLAYER (mp), FALSE);

	return mp->priv->uri != NULL;
}

void
rb_player_play (RBPlayer *mp, GError **error)
{
	g_return_if_fail (RB_IS_PLAYER (mp));
	g_return_if_fail (mp->priv->playbin != NULL);

	mp->priv->playing = TRUE;
	rb_player_sync_pipeline (mp, error);
}

void
rb_player_pause (RBPlayer *mp)
{
	g_return_if_fail (RB_IS_PLAYER (mp));

	if (!mp->priv->playing)
		return;

	mp->priv->playing = FALSE;
	g_return_if_fail (mp->priv->playbin != NULL);

	rb_player_sync_pipeline (mp, NULL);
}

gboolean
rb_player_playing (RBPlayer *mp)
{
	g_return_val_if_fail (RB_IS_PLAYER (mp), FALSE);

	return mp->priv->playing;
}

void
rb_player_set_replaygain (RBPlayer *mp,
			  double track_gain, double track_peak,
			  double album_gain, double album_peak)
{
	double scale;
	double gain = 0.0;
	double peak = 0.0;

	g_return_if_fail (RB_IS_PLAYER (mp));

	if (album_gain != 0.0)
		gain = album_gain;
	else
		gain = track_gain;

	if (gain == 0.0) {
		mp->priv->replaygain_scale = 1.0;
		rb_player_apply_volume (mp);
		return;
	}

	scale = pow (10.0, gain / 20.0);

	if (album_peak != 0.0)
		peak = album_peak;
	else
		peak = track_peak;

	if (peak != 0.0 && (scale * peak) > 1.0)
		scale = 1.0 / peak;

	if (scale > 15.0)
		scale = 15.0;

	rb_debug ("Scale: %f New volume: %f", scale, mp->priv->cur_volume * scale);
	mp->priv->replaygain_scale = scale;
	rb_player_apply_volume (mp);
}

void
rb_player_set_volume (RBPlayer *mp,
		      float volume)
{
	g_return_if_fail (RB_IS_PLAYER (mp));
	g_return_if_fail (volume >= 0.0f && volume <= 1.0f);

	mp->priv->cur_volume = volume;
	rb_player_apply_volume (mp);
}

float
rb_player_get_volume (RBPlayer *mp)
{
	g_return_val_if_fail (RB_IS_PLAYER (mp), 0.0f);

	return mp->priv->cur_volume;
}

gboolean
rb_player_seekable (RBPlayer *mp)
{
	GstQuery *query;
	gboolean seekable;

	g_return_val_if_fail (RB_IS_PLAYER (mp), FALSE);
	g_return_val_if_fail (mp->priv->playbin != NULL, FALSE);

	query = gst_query_new_seeking (GST_FORMAT_TIME);
	if (gst_element_query (mp->priv->playbin, query)) {
		gst_query_parse_seeking (query, NULL, &seekable, NULL, NULL);
		gst_query_unref (query);
		return seekable;
	}
	gst_query_unref (query);

	return !mp->priv->iradio_mode;
}

void
rb_player_set_time (RBPlayer *mp,
		    long time)
{
	g_return_if_fail (RB_IS_PLAYER (mp));
	g_return_if_fail (time >= 0);
	g_return_if_fail (mp->priv->playbin != NULL);

	gst_element_seek_simple (mp->priv->playbin,
				 GST_FORMAT_TIME,
				 GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
				 (gint64) time * GST_SECOND);
}

long
rb_player_get_time (RBPlayer *mp)
{
	gint64 pos = 0;

	g_return_val_if_fail (RB_IS_PLAYER (mp), -1);

	if (mp->priv->playbin == NULL)
		return -1;

	if (gst_element_query_position (mp->priv->playbin, GST_FORMAT_TIME, &pos) && pos >= 0)
		return (long) (pos / GST_SECOND);

	return 0;
}
