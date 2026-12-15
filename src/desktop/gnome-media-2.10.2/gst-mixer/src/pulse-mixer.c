/* GNOME Volume Control
 * Copyright (C) 2003-2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * pulse-mixer.c: PulseAudio mixer backend
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <string.h>
#include <glib/gi18n.h>
#include <pulse/glib-mainloop.h>

#include "pulse-mixer.h"

#define RECONNECT_SECONDS 2

/*
 * PulseMixerTrack
 */

G_DEFINE_TYPE (PulseMixerTrack, pulse_mixer_track, G_TYPE_OBJECT)

static void
pulse_mixer_track_finalize (GObject *object)
{
  PulseMixerTrack *track = PULSE_MIXER_TRACK (object);

  g_clear_pointer (&track->label, g_free);
  g_clear_pointer (&track->name, g_free);

  G_OBJECT_CLASS (pulse_mixer_track_parent_class)->finalize (object);
}

static void
pulse_mixer_track_class_init (PulseMixerTrackClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = pulse_mixer_track_finalize;
}

static void
pulse_mixer_track_init (PulseMixerTrack *track)
{
  track->index = PA_INVALID_INDEX;
  track->min_volume = 0;
  track->max_volume = 100;
}

/*
 * PulseMixerOptions
 */

G_DEFINE_TYPE (PulseMixerOptions, pulse_mixer_options, PULSE_TYPE_MIXER_TRACK)

static void
pulse_mixer_options_finalize (GObject *object)
{
  PulseMixerOptions *opts = PULSE_MIXER_OPTIONS (object);

  g_list_free_full (g_steal_pointer (&opts->values), g_free);
  g_clear_pointer (&opts->active_option, g_free);

  G_OBJECT_CLASS (pulse_mixer_options_parent_class)->finalize (object);
}

static void
pulse_mixer_options_class_init (PulseMixerOptionsClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = pulse_mixer_options_finalize;
}

static void
pulse_mixer_options_init (PulseMixerOptions *opts)
{
  opts->values = NULL;
  opts->active_option = NULL;
}

/*
 * PulseMixer
 */

typedef struct {
  guint32 index;
  gchar *name;
  gchar *label;
  PulseMixerTrackFlags flags;
  gint num_channels;
  gint volumes[PA_CHANNELS_MAX];
  pa_cvolume pa_volume;
  pa_channel_map channel_map;
  gboolean muted;
} IncomingTrack;

struct _PulseMixer {
  GObject parent;

  pa_glib_mainloop *loop;
  pa_context *context;
  guint reconnect_id;
  gboolean connected;
  gboolean has_loaded;

  GList *tracks;
  gchar *default_source;

  GList *incoming;
  gchar *incoming_default_source;
  gboolean reading;
  gboolean read_again;

  guint pending_changes;
};

enum {
  SIGNAL_CHANGED,
  SIGNAL_TRACKS_CHANGED,
  NUM_SIGNALS
};

static guint signals[NUM_SIGNALS];

static void read_server (PulseMixer *mixer);
static void connect_to_server (PulseMixer *mixer);

G_DEFINE_TYPE (PulseMixer, pulse_mixer, G_TYPE_OBJECT)

static gint
pa_volume_to_percent (pa_volume_t vol)
{
  guint64 pct;

  if (vol >= PA_VOLUME_NORM)
    return 100;

  pct = ((guint64) vol * 100 + PA_VOLUME_NORM / 2) / PA_VOLUME_NORM;
  return (gint) MIN (pct, 100);
}

static pa_volume_t
percent_to_pa_volume (gint pct)
{
  if (pct <= 0)
    return PA_VOLUME_MUTED;
  if (pct >= 100)
    return PA_VOLUME_NORM;

  return (pa_volume_t) (((guint64) pct * PA_VOLUME_NORM + 50) / 100);
}

static void
free_incoming_track (gpointer data)
{
  IncomingTrack *inc = data;

  g_free (inc->name);
  g_free (inc->label);
  g_free (inc);
}

static void
clear_incoming (PulseMixer *mixer)
{
  g_list_free_full (g_steal_pointer (&mixer->incoming), free_incoming_track);
  g_clear_pointer (&mixer->incoming_default_source, g_free);
}

static void
finish_operation (pa_operation *op)
{
  if (op)
    pa_operation_unref (op);
}

static void
add_incoming (PulseMixer *mixer,
              guint32 index,
              const char *name,
              const char *description,
              PulseMixerTrackFlags flags,
              const pa_cvolume *volume,
              const pa_channel_map *channel_map,
              gboolean muted)
{
  IncomingTrack *inc;
  gint channels, i;

  if (!volume || volume->channels == 0)
    return;

  channels = (gint) MIN (volume->channels, PA_CHANNELS_MAX);

  inc = g_new0 (IncomingTrack, 1);
  inc->index = index;
  inc->name = g_strdup (name ? name : "");
  inc->label = g_strdup ((description && description[0] != '\0') ? description : inc->name);
  inc->flags = flags;
  if (muted)
    inc->flags |= PULSE_MIXER_TRACK_MUTE;
  inc->num_channels = channels;
  inc->pa_volume = *volume;
  inc->pa_volume.channels = (uint8_t) channels;
  if (channel_map)
    inc->channel_map = *channel_map;
  inc->muted = muted;

  for (i = 0; i < channels; i++)
    inc->volumes[i] = pa_volume_to_percent (volume->values[i]);

  mixer->incoming = g_list_append (mixer->incoming, inc);
}

static gboolean
tracks_structure_matches (PulseMixer *mixer)
{
  GList *a, *b;

  for (a = mixer->tracks, b = mixer->incoming;
       a != NULL && b != NULL;
       a = a->next, b = b->next) {
    PulseMixerTrack *track = PULSE_MIXER_TRACK (a->data);
    IncomingTrack *inc = b->data;
    PulseMixerTrackFlags dir_mask = PULSE_MIXER_TRACK_INPUT | PULSE_MIXER_TRACK_OUTPUT;

    if ((track->flags & dir_mask) != (inc->flags & dir_mask))
      return FALSE;
    if (track->index != inc->index)
      return FALSE;
    if (track->num_channels != inc->num_channels)
      return FALSE;
    if (g_strcmp0 (track->name, inc->name) != 0)
      return FALSE;
    if (g_strcmp0 (track->label, inc->label) != 0)
      return FALSE;
  }

  return (a == NULL && b == NULL);
}

static void
apply_incoming (PulseMixer *mixer)
{
  g_free (mixer->default_source);
  mixer->default_source = g_steal_pointer (&mixer->incoming_default_source);

  if (mixer->has_loaded && tracks_structure_matches (mixer)) {
    GList *a, *b;

    for (a = mixer->tracks, b = mixer->incoming;
         a != NULL && b != NULL;
         a = a->next, b = b->next) {
      PulseMixerTrack *track = PULSE_MIXER_TRACK (a->data);
      IncomingTrack *inc = b->data;

      track->flags = inc->flags;
      track->muted = inc->muted;
      track->pa_volume = inc->pa_volume;
      track->channel_map = inc->channel_map;
      memcpy (track->volumes, inc->volumes, sizeof (track->volumes));
    }

    clear_incoming (mixer);
    g_signal_emit (mixer, signals[SIGNAL_CHANGED], 0);
  } else {
    GList *new_tracks = NULL;
    GList *item;

    for (item = mixer->incoming; item != NULL; item = item->next) {
      IncomingTrack *inc = item->data;
      PulseMixerTrack *track = g_object_new (PULSE_TYPE_MIXER_TRACK, NULL);

      track->index = inc->index;
      track->name = g_steal_pointer (&inc->name);
      track->label = g_steal_pointer (&inc->label);
      track->flags = inc->flags;
      track->num_channels = inc->num_channels;
      track->min_volume = 0;
      track->max_volume = 100;
      track->muted = inc->muted;
      track->pa_volume = inc->pa_volume;
      track->channel_map = inc->channel_map;
      memcpy (track->volumes, inc->volumes, sizeof (track->volumes));

      new_tracks = g_list_append (new_tracks, track);
    }

    clear_incoming (mixer);
    g_list_free_full (g_steal_pointer (&mixer->tracks), g_object_unref);
    mixer->tracks = new_tracks;
    mixer->has_loaded = TRUE;

    g_signal_emit (mixer, signals[SIGNAL_TRACKS_CHANGED], 0);
  }
}

static void
server_received (pa_context *context, const pa_server_info *info, void *data)
{
  PulseMixer *mixer = PULSE_MIXER (data);

  if (!info)
    return;

  g_free (mixer->incoming_default_source);
  mixer->incoming_default_source = g_strdup (info->default_source_name);
}

static void
sink_received (pa_context *context, const pa_sink_info *info, int eol, void *data)
{
  PulseMixer *mixer = PULSE_MIXER (data);

  if (eol || !info)
    return;

  add_incoming (mixer, info->index, info->name, info->description,
                PULSE_MIXER_TRACK_OUTPUT, &info->volume, &info->channel_map,
                info->mute != 0);
}

static void
source_received (pa_context *context, const pa_source_info *info, int eol, void *data)
{
  PulseMixer *mixer = PULSE_MIXER (data);

  if (!eol) {
    if (info && info->monitor_of_sink == PA_INVALID_INDEX) {
      PulseMixerTrackFlags flags = PULSE_MIXER_TRACK_INPUT;

      if (mixer->incoming_default_source &&
          g_strcmp0 (info->name, mixer->incoming_default_source) == 0)
        flags |= PULSE_MIXER_TRACK_RECORD;

      add_incoming (mixer, info->index, info->name, info->description,
                    flags, &info->volume, &info->channel_map,
                    info->mute != 0);
    }
    return;
  }

  mixer->reading = FALSE;

  if (eol < 0) {
    clear_incoming (mixer);
    if (mixer->read_again && !mixer->pending_changes)
      read_server (mixer);
    return;
  }

  if (!mixer->pending_changes && !mixer->read_again) {
    apply_incoming (mixer);
  } else if (!mixer->pending_changes) {
    read_server (mixer);
  }
}

static void
read_server (PulseMixer *mixer)
{
  if (!mixer->context || pa_context_get_state (mixer->context) != PA_CONTEXT_READY)
    return;

  mixer->read_again = mixer->reading;
  if (mixer->reading || mixer->pending_changes)
    return;

  mixer->reading = TRUE;
  clear_incoming (mixer);

  finish_operation (pa_context_get_server_info (mixer->context, server_received, mixer));
  finish_operation (pa_context_get_sink_info_list (mixer->context, sink_received, mixer));
  finish_operation (pa_context_get_source_info_list (mixer->context, source_received, mixer));
}

static void
server_changed (pa_context *context,
                pa_subscription_event_type_t event,
                uint32_t index,
                void *data)
{
  PulseMixer *mixer = PULSE_MIXER (data);
  pa_subscription_event_type_t facility = event & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;

  if (facility == PA_SUBSCRIPTION_EVENT_SINK ||
      facility == PA_SUBSCRIPTION_EVENT_SOURCE ||
      facility == PA_SUBSCRIPTION_EVENT_SERVER) {
    read_server (mixer);
  }
}

static gboolean
reconnect_cb (gpointer data)
{
  PulseMixer *mixer = PULSE_MIXER (data);

  mixer->reconnect_id = 0;
  connect_to_server (mixer);
  return G_SOURCE_REMOVE;
}

static void
disconnect_from_server (PulseMixer *mixer)
{
  if (mixer->reconnect_id != 0) {
    g_source_remove (mixer->reconnect_id);
    mixer->reconnect_id = 0;
  }

  if (mixer->context) {
    pa_context_set_state_callback (mixer->context, NULL, NULL);
    pa_context_set_subscribe_callback (mixer->context, NULL, NULL);
    pa_context_disconnect (mixer->context);
    pa_context_unref (mixer->context);
    mixer->context = NULL;
  }

  mixer->connected = FALSE;
  mixer->has_loaded = FALSE;
  mixer->reading = FALSE;
  mixer->read_again = FALSE;
  mixer->pending_changes = 0;

  clear_incoming (mixer);
  g_list_free_full (g_steal_pointer (&mixer->tracks), g_object_unref);
  g_clear_pointer (&mixer->default_source, g_free);
}

static void
state_changed (pa_context *context, void *data)
{
  PulseMixer *mixer = PULSE_MIXER (data);

  switch (pa_context_get_state (context)) {
    case PA_CONTEXT_READY:
      mixer->connected = TRUE;
      pa_context_set_subscribe_callback (context, server_changed, mixer);
      finish_operation (pa_context_subscribe (context,
                                              PA_SUBSCRIPTION_MASK_SINK |
                                              PA_SUBSCRIPTION_MASK_SOURCE |
                                              PA_SUBSCRIPTION_MASK_SERVER,
                                              NULL, NULL));
      read_server (mixer);
      break;

    case PA_CONTEXT_FAILED:
    case PA_CONTEXT_TERMINATED: {
      gboolean had_state = mixer->connected || mixer->tracks != NULL;

      mixer->connected = FALSE;
      mixer->has_loaded = FALSE;
      mixer->reading = FALSE;
      mixer->read_again = FALSE;
      mixer->pending_changes = 0;

      clear_incoming (mixer);
      g_list_free_full (g_steal_pointer (&mixer->tracks), g_object_unref);
      g_clear_pointer (&mixer->default_source, g_free);

      if (mixer->reconnect_id == 0)
        mixer->reconnect_id = g_timeout_add_seconds (RECONNECT_SECONDS,
                                                     reconnect_cb, mixer);

      if (had_state)
        g_signal_emit (mixer, signals[SIGNAL_TRACKS_CHANGED], 0);
      break;
    }

    default:
      break;
  }
}

static void
connect_to_server (PulseMixer *mixer)
{
  disconnect_from_server (mixer);

  if (!mixer->loop)
    return;

  mixer->context = pa_context_new (pa_glib_mainloop_get_api (mixer->loop),
                                   _("Volume Control"));
  if (!mixer->context) {
    if (mixer->reconnect_id == 0)
      mixer->reconnect_id = g_timeout_add_seconds (RECONNECT_SECONDS,
                                                   reconnect_cb, mixer);
    return;
  }

  pa_context_set_state_callback (mixer->context, state_changed, mixer);
  if (pa_context_connect (mixer->context, NULL, PA_CONTEXT_NOFAIL, NULL) < 0) {
    if (mixer->reconnect_id == 0)
      mixer->reconnect_id = g_timeout_add_seconds (RECONNECT_SECONDS,
                                                   reconnect_cb, mixer);
  }
}

static void
pulse_mixer_finalize (GObject *object)
{
  PulseMixer *mixer = PULSE_MIXER (object);

  disconnect_from_server (mixer);
  g_clear_pointer (&mixer->loop, pa_glib_mainloop_free);

  G_OBJECT_CLASS (pulse_mixer_parent_class)->finalize (object);
}

static void
pulse_mixer_class_init (PulseMixerClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = pulse_mixer_finalize;

  signals[SIGNAL_CHANGED] =
    g_signal_new ("changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL,
                  G_TYPE_NONE, 0);

  signals[SIGNAL_TRACKS_CHANGED] =
    g_signal_new ("tracks-changed",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL,
                  G_TYPE_NONE, 0);
}

static void
pulse_mixer_init (PulseMixer *mixer)
{
  mixer->loop = pa_glib_mainloop_new (NULL);
  if (mixer->loop)
    connect_to_server (mixer);
}

PulseMixer *
pulse_mixer_new (void)
{
  PulseMixer *mixer = g_object_new (PULSE_TYPE_MIXER, NULL);

  if (!mixer->loop) {
    g_object_unref (mixer);
    return NULL;
  }

  return mixer;
}

gboolean
pulse_mixer_is_connected (PulseMixer *mixer)
{
  g_return_val_if_fail (PULSE_IS_MIXER (mixer), FALSE);

  return mixer->connected;
}

const GList *
pulse_mixer_list_tracks (PulseMixer *mixer)
{
  g_return_val_if_fail (PULSE_IS_MIXER (mixer), NULL);

  return mixer->tracks;
}

static void
change_confirmed (pa_context *context, int success, void *data)
{
  PulseMixer *mixer = PULSE_MIXER (data);

  if (mixer->pending_changes > 0)
    mixer->pending_changes--;
  if (mixer->pending_changes == 0)
    read_server (mixer);
}

static void
change_sent (PulseMixer *mixer, pa_operation *op)
{
  if (op) {
    mixer->pending_changes++;
    pa_operation_unref (op);
  }
  g_signal_emit (mixer, signals[SIGNAL_CHANGED], 0);
}

void
pulse_mixer_get_volume (PulseMixer      *mixer,
                        PulseMixerTrack *track,
                        gint            *volumes)
{
  gint i;

  g_return_if_fail (PULSE_IS_MIXER (mixer));
  g_return_if_fail (PULSE_IS_MIXER_TRACK (track));
  g_return_if_fail (volumes != NULL);

  for (i = 0; i < track->num_channels; i++)
    volumes[i] = track->volumes[i];
}

void
pulse_mixer_set_volume (PulseMixer      *mixer,
                        PulseMixerTrack *track,
                        const gint      *volumes)
{
  pa_operation *op = NULL;
  gint i;

  g_return_if_fail (PULSE_IS_MIXER (mixer));
  g_return_if_fail (PULSE_IS_MIXER_TRACK (track));
  g_return_if_fail (volumes != NULL);

  track->pa_volume.channels = (uint8_t) track->num_channels;
  for (i = 0; i < track->num_channels; i++) {
    gint v = CLAMP (volumes[i], track->min_volume, track->max_volume);

    track->volumes[i] = v;
    track->pa_volume.values[i] = percent_to_pa_volume (v);
  }

  if (!mixer->context || pa_context_get_state (mixer->context) != PA_CONTEXT_READY)
    return;

  if (track->flags & PULSE_MIXER_TRACK_OUTPUT) {
    op = pa_context_set_sink_volume_by_index (mixer->context, track->index,
                                              &track->pa_volume,
                                              change_confirmed, mixer);
  } else if (track->flags & PULSE_MIXER_TRACK_INPUT) {
    op = pa_context_set_source_volume_by_index (mixer->context, track->index,
                                                &track->pa_volume,
                                                change_confirmed, mixer);
  }

  change_sent (mixer, op);
}

void
pulse_mixer_set_mute (PulseMixer      *mixer,
                      PulseMixerTrack *track,
                      gboolean         mute)
{
  pa_operation *op = NULL;

  g_return_if_fail (PULSE_IS_MIXER (mixer));
  g_return_if_fail (PULSE_IS_MIXER_TRACK (track));

  track->muted = mute ? TRUE : FALSE;
  if (track->muted)
    track->flags |= PULSE_MIXER_TRACK_MUTE;
  else
    track->flags &= ~PULSE_MIXER_TRACK_MUTE;

  if (!mixer->context || pa_context_get_state (mixer->context) != PA_CONTEXT_READY)
    return;

  if (track->flags & PULSE_MIXER_TRACK_OUTPUT) {
    op = pa_context_set_sink_mute_by_index (mixer->context, track->index,
                                            track->muted ? 1 : 0,
                                            change_confirmed, mixer);
  } else if (track->flags & PULSE_MIXER_TRACK_INPUT) {
    op = pa_context_set_source_mute_by_index (mixer->context, track->index,
                                              track->muted ? 1 : 0,
                                              change_confirmed, mixer);
  }

  change_sent (mixer, op);
}

void
pulse_mixer_set_record (PulseMixer      *mixer,
                        PulseMixerTrack *track,
                        gboolean         record)
{
  pa_operation *op = NULL;
  GList *item;

  g_return_if_fail (PULSE_IS_MIXER (mixer));
  g_return_if_fail (PULSE_IS_MIXER_TRACK (track));

  if (!(track->flags & PULSE_MIXER_TRACK_INPUT))
    return;

  if (record) {
    for (item = mixer->tracks; item != NULL; item = item->next) {
      PulseMixerTrack *other = PULSE_MIXER_TRACK (item->data);

      if (other->flags & PULSE_MIXER_TRACK_INPUT)
        other->flags &= ~PULSE_MIXER_TRACK_RECORD;
    }
    track->flags |= PULSE_MIXER_TRACK_RECORD;

    g_free (mixer->default_source);
    mixer->default_source = g_strdup (track->name);

    if (mixer->context &&
        pa_context_get_state (mixer->context) == PA_CONTEXT_READY &&
        track->name && track->name[0] != '\0') {
      op = pa_context_set_default_source (mixer->context, track->name,
                                          change_confirmed, mixer);
    }

    change_sent (mixer, op);
  } else {
    g_signal_emit (mixer, signals[SIGNAL_CHANGED], 0);
  }
}

const gchar *
pulse_mixer_get_option (PulseMixer        *mixer,
                        PulseMixerOptions *opts)
{
  g_return_val_if_fail (PULSE_IS_MIXER (mixer), NULL);
  g_return_val_if_fail (PULSE_IS_MIXER_OPTIONS (opts), NULL);

  return opts->active_option;
}

void
pulse_mixer_set_option (PulseMixer        *mixer,
                        PulseMixerOptions *opts,
                        const gchar       *value)
{
  g_return_if_fail (PULSE_IS_MIXER (mixer));
  g_return_if_fail (PULSE_IS_MIXER_OPTIONS (opts));

  g_free (opts->active_option);
  opts->active_option = g_strdup (value);
  g_signal_emit (mixer, signals[SIGNAL_CHANGED], 0);
}
