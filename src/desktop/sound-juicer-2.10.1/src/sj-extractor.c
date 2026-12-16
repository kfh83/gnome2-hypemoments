/*
 * Copyright (C) 2003 Ross Burton <ross@burtonini.com>
 *
 * Sound Juicer - sj-extractor.c (GStreamer 1.0 port)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <string.h>
#include <glib.h>
#include <glib/gi18n.h>
#include <glib-object.h>
#include <gst/gst.h>
#include <profiles/gnome-media-profiles.h>
#include "sj-extractor.h"
#include "sj-structures.h"
#include "sj-error.h"
#include "sj-util.h"

enum {
  PROP_0,
  PROP_PROFILE,
};

enum {
  PROGRESS,
  COMPLETION,
  ERROR,
  LAST_SIGNAL
};

static guint sje_table_signals[LAST_SIGNAL] = { 0 };

#define DEFAULT_AUDIO_PROFILE_NAME "cdlossy"

struct SjExtractorPrivate {
  GMAudioProfile *profile;
  gboolean rebuild_pipeline;
  GstElement *pipeline;
  GstElement *cdparanoia;
  GstElement *encoder;
  GstElement *filesink;
  GstFormat track_format;
  GstPad *source_pad;
  char *device_path;
  int paranoia_mode;
  gint64 track_start;
  int seconds;
  GError *construct_error;
  guint bus_watch_id;
  guint tick_id;
  gboolean test_mode;
};

static void build_pipeline (SjExtractor *extractor);
static void sj_extractor_set_property (GObject *object, guint property_id,
                                       const GValue *value, GParamSpec *pspec);
static void sj_extractor_get_property (GObject *object, guint property_id,
                                       GValue *value, GParamSpec *pspec);
static void sj_extractor_finalize (GObject *object);

G_DEFINE_TYPE (SjExtractor, sj_extractor, G_TYPE_OBJECT)

static void
sj_extractor_class_init (SjExtractorClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->set_property = sj_extractor_set_property;
  object_class->get_property = sj_extractor_get_property;
  object_class->finalize = sj_extractor_finalize;

  g_object_class_install_property (object_class, PROP_PROFILE,
                                   g_param_spec_pointer ("profile",
                                                         _("GNOME Audio Profile"),
                                                         _("The GNOME Audio Profile used for encoding audio"),
                                                         G_PARAM_READWRITE));

  sje_table_signals[PROGRESS] =
    g_signal_new ("progress",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SjExtractorClass, progress),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__INT,
                  G_TYPE_NONE, 1, G_TYPE_INT);
  sje_table_signals[COMPLETION] =
    g_signal_new ("completion",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SjExtractorClass, completion),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
  sje_table_signals[ERROR] =
    g_signal_new ("error",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SjExtractorClass, error),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__POINTER,
                  G_TYPE_NONE, 1, G_TYPE_POINTER);
}

static void
sj_extractor_init (SjExtractor *extractor)
{
  extractor->priv = g_new0 (SjExtractorPrivate, 1);
  extractor->priv->profile = gm_audio_profile_lookup (DEFAULT_AUDIO_PROFILE_NAME);
  extractor->priv->rebuild_pipeline = TRUE;
}

static void
sj_extractor_set_property (GObject *object, guint property_id,
                           const GValue *value, GParamSpec *pspec)
{
  SjExtractorPrivate *priv = SJ_EXTRACTOR (object)->priv;
  switch (property_id) {
  case PROP_PROFILE:
    priv->profile = (GMAudioProfile *) g_value_get_pointer (value);
    priv->rebuild_pipeline = TRUE;
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
  }
}

static void
sj_extractor_get_property (GObject *object, guint property_id,
                           GValue *value, GParamSpec *pspec)
{
  SjExtractorPrivate *priv = SJ_EXTRACTOR (object)->priv;
  switch (property_id) {
  case PROP_PROFILE:
    g_value_set_pointer (value, priv->profile);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
  }
}

static void
free_pipeline (SjExtractor *extractor)
{
  SjExtractorPrivate *priv = extractor->priv;

  if (priv->tick_id != 0) {
    g_source_remove (priv->tick_id);
    priv->tick_id = 0;
  }
  if (priv->bus_watch_id != 0) {
    g_source_remove (priv->bus_watch_id);
    priv->bus_watch_id = 0;
  }
  if (priv->source_pad != NULL) {
    gst_object_unref (priv->source_pad);
    priv->source_pad = NULL;
  }
  if (priv->pipeline != NULL) {
    gst_element_set_state (priv->pipeline, GST_STATE_NULL);
    gst_object_unref (GST_OBJECT (priv->pipeline));
    priv->pipeline = NULL;
  }
  priv->cdparanoia = NULL;
  priv->encoder = NULL;
  priv->filesink = NULL;
}

static void
sj_extractor_finalize (GObject *object)
{
  SjExtractor *extractor = SJ_EXTRACTOR (object);

  free_pipeline (extractor);
  g_clear_error (&extractor->priv->construct_error);
  g_free (extractor->priv->device_path);
  g_free (extractor->priv);
  extractor->priv = NULL;

  G_OBJECT_CLASS (sj_extractor_parent_class)->finalize (object);
}

/* Translate legacy GNOME 2.10 GStreamer 0.8 audio profile pipelines to GStreamer 1.0 */
static char *
translate_gst_pipeline (const char *profile_pipeline)
{
  GString *out;
  const char *p;

  if (profile_pipeline == NULL || *profile_pipeline == '\0')
    return g_strdup ("audioconvert ! audioresample ! wavenc");

  out = g_string_new ("audioconvert ! audioresample ! ");
  p = profile_pipeline;
  while (*p != '\0') {
    if (g_str_has_prefix (p, "audio/x-raw-int")) {
      g_string_append (out, "audio/x-raw");
      p += strlen ("audio/x-raw-int");
    } else if (g_str_has_prefix (p, "audio/x-raw-float")) {
      g_string_append (out, "audio/x-raw");
      p += strlen ("audio/x-raw-float");
    } else {
      g_string_append_c (out, *p);
      p++;
    }
  }

  /* GStreamer 0.8 vorbisenc/speexenc profiles omitted oggmux */
  if ((strstr (out->str, "vorbisenc") != NULL || strstr (out->str, "speexenc") != NULL)
      && strstr (out->str, "oggmux") == NULL) {
    g_string_append (out, " ! oggmux");
  }

  return g_string_free (out, FALSE);
}

static GstElement *
build_encoder (SjExtractor *extractor)
{
  SjExtractorPrivate *priv = extractor->priv;
  const char *raw_desc = NULL;
  char *pipeline;
  GError *err = NULL;
  GstElement *element;

  if (priv->profile != NULL)
    raw_desc = gm_audio_profile_get_pipeline (priv->profile);

  pipeline = translate_gst_pipeline (raw_desc);
  element = gst_parse_bin_from_description (pipeline, TRUE, &err);
  if (element == NULL) {
    g_warning ("Failed to build encoder bin '%s': %s",
               pipeline, err ? err->message : "unknown");
    g_clear_error (&err);
  }
  g_free (pipeline);
  return element;
}

static gboolean
bus_cb (GstBus *bus, GstMessage *message, gpointer user_data)
{
  SjExtractor *extractor = SJ_EXTRACTOR (user_data);
  SjExtractorPrivate *priv = extractor->priv;

  switch (GST_MESSAGE_TYPE (message)) {
  case GST_MESSAGE_EOS:
    if (priv->tick_id != 0) {
      g_source_remove (priv->tick_id);
      priv->tick_id = 0;
    }
    if (priv->pipeline != NULL)
      gst_element_set_state (priv->pipeline, GST_STATE_NULL);
    priv->rebuild_pipeline = TRUE;
    g_signal_emit (G_OBJECT (extractor), sje_table_signals[COMPLETION], 0);
    break;

  case GST_MESSAGE_ERROR: {
    GError *err = NULL;
    gchar *debug = NULL;

    gst_message_parse_error (message, &err, &debug);
    if (priv->tick_id != 0) {
      g_source_remove (priv->tick_id);
      priv->tick_id = 0;
    }
    if (priv->pipeline != NULL)
      gst_element_set_state (priv->pipeline, GST_STATE_NULL);
    priv->rebuild_pipeline = TRUE;
    g_signal_emit (G_OBJECT (extractor), sje_table_signals[ERROR], 0, err);
    g_clear_error (&err);
    g_free (debug);
    break;
  }

  default:
    break;
  }

  return TRUE;
}

static void
build_pipeline (SjExtractor *extractor)
{
  SjExtractorPrivate *priv = extractor->priv;
  const char *test_src;
  GstBus *bus;

  free_pipeline (extractor);
  g_clear_error (&priv->construct_error);

  priv->pipeline = gst_pipeline_new ("pipeline");
  bus = gst_pipeline_get_bus (GST_PIPELINE (priv->pipeline));
  priv->bus_watch_id = gst_bus_add_watch (bus, bus_cb, extractor);
  gst_object_unref (bus);

  test_src = g_getenv ("SJ_TEST_SOURCE");
  if (test_src != NULL && *test_src != '\0') {
    GError *err = NULL;
    priv->test_mode = TRUE;
    priv->cdparanoia = gst_parse_bin_from_description (test_src, TRUE, &err);
    if (priv->cdparanoia == NULL) {
      g_set_error (&priv->construct_error,
                   SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                   "Could not create test source '%s': %s",
                   test_src, err ? err->message : "unknown");
      g_clear_error (&err);
      return;
    }
  } else {
    priv->test_mode = FALSE;
    priv->cdparanoia = gst_element_factory_make ("cdparanoiasrc", "cdparanoia");
    if (priv->cdparanoia == NULL) {
      g_set_error (&priv->construct_error,
                   SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                   _("Could not create GStreamer cdparanoia reader"));
      return;
    }
    if (priv->device_path != NULL)
      g_object_set (G_OBJECT (priv->cdparanoia), "device", priv->device_path, NULL);
    g_object_set (G_OBJECT (priv->cdparanoia), "paranoia-mode", priv->paranoia_mode, NULL);
    priv->track_format = gst_format_get_by_nick ("track");
  }

  priv->source_pad = gst_element_get_static_pad (priv->cdparanoia, "src");

  priv->encoder = build_encoder (extractor);
  if (priv->encoder == NULL) {
    g_set_error (&priv->construct_error,
                 SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("Could not create GStreamer encoder (%s)"),
                 priv->profile ? gm_audio_profile_get_name (priv->profile) : "default");
    return;
  }

  priv->filesink = gst_element_factory_make ("filesink", "filesink");
  if (priv->filesink == NULL) {
    g_set_error (&priv->construct_error,
                 SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("Could not create GStreamer file output"));
    return;
  }

  gst_bin_add_many (GST_BIN (priv->pipeline), priv->cdparanoia, priv->encoder, priv->filesink, NULL);
  if (!gst_element_link_many (priv->cdparanoia, priv->encoder, priv->filesink, NULL)) {
    g_set_error (&priv->construct_error,
                 SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("Could not link GStreamer extraction pipeline"));
    return;
  }

  priv->rebuild_pipeline = FALSE;
}

static gboolean
tick_timeout_cb (gpointer data)
{
  SjExtractor *extractor = SJ_EXTRACTOR (data);
  SjExtractorPrivate *priv = extractor->priv;
  GstState state = GST_STATE_NULL;
  gint64 nanos = 0;
  gint secs;

  if (priv->pipeline == NULL) {
    priv->tick_id = 0;
    return FALSE;
  }

  gst_element_get_state (priv->pipeline, &state, NULL, 0);
  if (state != GST_STATE_PLAYING) {
    priv->tick_id = 0;
    return FALSE;
  }

  if (gst_element_query_position (priv->pipeline, GST_FORMAT_TIME, &nanos)) {
    secs = (gint) (nanos / GST_SECOND);
    if (secs != priv->seconds) {
      priv->seconds = secs;
      g_signal_emit (G_OBJECT (extractor),
                     sje_table_signals[PROGRESS],
                     0, (gint) (secs - priv->track_start));
    }
  }

  return TRUE;
}

GObject *
sj_extractor_new (void)
{
  return g_object_new (sj_extractor_get_type (), NULL);
}

GError *
sj_extractor_get_new_error (SjExtractor *extractor)
{
  GError *error = NULL;
  if (extractor == NULL || extractor->priv == NULL) {
    g_set_error (&error,
                 SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("Extractor object is not valid. This is bad, check your console for errors."));
    return error;
  }
  return extractor->priv->construct_error;
}

void
sj_extractor_set_device (SjExtractor *extractor, const char *device)
{
  g_return_if_fail (SJ_IS_EXTRACTOR (extractor));
  g_return_if_fail (device != NULL);

  g_free (extractor->priv->device_path);
  extractor->priv->device_path = g_strdup (device);

  if (extractor->priv->cdparanoia != NULL && !extractor->priv->test_mode)
    g_object_set (G_OBJECT (extractor->priv->cdparanoia), "device", device, NULL);
}

void
sj_extractor_set_paranoia (SjExtractor *extractor, const int paranoia_mode)
{
  g_return_if_fail (SJ_IS_EXTRACTOR (extractor));

  extractor->priv->paranoia_mode = paranoia_mode;
  if (extractor->priv->cdparanoia != NULL && !extractor->priv->test_mode)
    g_object_set (G_OBJECT (extractor->priv->cdparanoia), "paranoia-mode", paranoia_mode, NULL);
}

static void
apply_tags_to_bin (GstElement *encoder, const TrackDetails *track)
{
  GstIterator *it;
  GValue item = G_VALUE_INIT;
  gboolean done = FALSE;

  if (!GST_IS_BIN (encoder)) {
    if (GST_IS_TAG_SETTER (encoder)) {
      gst_tag_setter_add_tags (GST_TAG_SETTER (encoder),
                               GST_TAG_MERGE_REPLACE_ALL,
                               GST_TAG_TITLE, track->title,
                               GST_TAG_ARTIST, track->artist,
                               GST_TAG_TRACK_NUMBER, (guint) track->number,
                               GST_TAG_TRACK_COUNT, (guint) (track->album ? track->album->number : 0),
                               GST_TAG_ALBUM, track->album ? track->album->title : "",
                               GST_TAG_ENCODER, _("Sound Juicer"),
                               GST_TAG_ENCODER_VERSION, VERSION,
                               NULL);
      if (track->genre != LAST_GENRE) {
        gst_tag_setter_add_tags (GST_TAG_SETTER (encoder),
                                 GST_TAG_MERGE_APPEND,
                                 GST_TAG_GENRE, sj_genre_name (track->genre),
                                 NULL);
      }
    }
    return;
  }

  it = gst_bin_iterate_recurse (GST_BIN (encoder));
  while (!done) {
    switch (gst_iterator_next (it, &item)) {
    case GST_ITERATOR_OK: {
      GstElement *elt = GST_ELEMENT (g_value_get_object (&item));
      if (GST_IS_TAG_SETTER (elt)) {
        gst_tag_setter_add_tags (GST_TAG_SETTER (elt),
                                 GST_TAG_MERGE_REPLACE_ALL,
                                 GST_TAG_TITLE, track->title,
                                 GST_TAG_ARTIST, track->artist,
                                 GST_TAG_TRACK_NUMBER, (guint) track->number,
                                 GST_TAG_TRACK_COUNT, (guint) (track->album ? track->album->number : 0),
                                 GST_TAG_ALBUM, track->album ? track->album->title : "",
                                 GST_TAG_ENCODER, _("Sound Juicer"),
                                 GST_TAG_ENCODER_VERSION, VERSION,
                                 NULL);
        if (track->genre != LAST_GENRE) {
          gst_tag_setter_add_tags (GST_TAG_SETTER (elt),
                                   GST_TAG_MERGE_APPEND,
                                   GST_TAG_GENRE, sj_genre_name (track->genre),
                                   NULL);
        }
      }
      g_value_reset (&item);
      break;
    }
    case GST_ITERATOR_RESYNC:
      gst_iterator_resync (it);
      break;
    default:
      done = TRUE;
      break;
    }
  }
  g_value_unset (&item);
  gst_iterator_free (it);
}

void
sj_extractor_extract_track (SjExtractor *extractor, const TrackDetails *track,
                            const char *path, GError **error)
{
  SjExtractorPrivate *priv;

  g_return_if_fail (SJ_IS_EXTRACTOR (extractor));
  g_return_if_fail (path != NULL);
  g_return_if_fail (track != NULL);

  priv = extractor->priv;

  if (priv->rebuild_pipeline || priv->pipeline == NULL) {
    build_pipeline (extractor);
    if (priv->construct_error != NULL) {
      if (error != NULL)
        *error = g_error_copy (priv->construct_error);
      g_clear_error (&priv->construct_error);
      return;
    }
  }

  gst_element_set_state (priv->filesink, GST_STATE_NULL);
  g_object_set (G_OBJECT (priv->filesink), "location", path, NULL);

  apply_tags_to_bin (priv->encoder, track);

  priv->seconds = 0;
  priv->track_start = 0;

  if (!priv->test_mode) {
    g_object_set (G_OBJECT (priv->cdparanoia), "track", (guint) track->number, NULL);
  }

  if (gst_element_set_state (priv->pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE) {
    g_set_error (error,
                 SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("Could not start GStreamer extraction pipeline"));
    return;
  }

  if (priv->tick_id != 0)
    g_source_remove (priv->tick_id);
  priv->tick_id = g_timeout_add (200, tick_timeout_cb, extractor);
}

void
sj_extractor_cancel_extract (SjExtractor *extractor)
{
  SjExtractorPrivate *priv;

  g_return_if_fail (SJ_IS_EXTRACTOR (extractor));
  priv = extractor->priv;

  if (priv->tick_id != 0) {
    g_source_remove (priv->tick_id);
    priv->tick_id = 0;
  }
  if (priv->pipeline != NULL)
    gst_element_set_state (priv->pipeline, GST_STATE_NULL);

  priv->rebuild_pipeline = TRUE;
}

gboolean
sj_extractor_supports_encoding (GError **error)
{
  GstElementFactory *factory;

  factory = gst_element_factory_find ("cdparanoiasrc");
  if (factory == NULL) {
    g_set_error (error, SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("The plugin necessary for CD access was not found"));
    return FALSE;
  }
  gst_object_unref (factory);

  factory = gst_element_factory_find ("filesink");
  if (factory == NULL) {
    g_set_error (error, SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("The plugin necessary for file access was not found"));
    return FALSE;
  }
  gst_object_unref (factory);

  return TRUE;
}

gboolean
sj_extractor_supports_profile (GMAudioProfile *profile)
{
  GstElement *element;
  GError *error = NULL;
  char *pipeline;

  if (profile == NULL)
    return FALSE;

  pipeline = translate_gst_pipeline (gm_audio_profile_get_pipeline (profile));
  element = gst_parse_bin_from_description (pipeline, TRUE, &error);
  g_free (pipeline);
  g_clear_error (&error);
  if (element != NULL) {
    gst_object_unref (GST_OBJECT (element));
    return TRUE;
  }
  return FALSE;
}
