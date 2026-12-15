/* GNOME Volume Control
 * Copyright (C) 2003-2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * pulse-mixer.h: PulseAudio mixer backend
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

#ifndef __GVC_PULSE_MIXER_H__
#define __GVC_PULSE_MIXER_H__

#include <glib.h>
#include <glib-object.h>
#include <pulse/pulseaudio.h>

G_BEGIN_DECLS

typedef enum {
  PULSE_MIXER_TRACK_INPUT  = (1 << 0),
  PULSE_MIXER_TRACK_OUTPUT = (1 << 1),
  PULSE_MIXER_TRACK_MUTE   = (1 << 2),
  PULSE_MIXER_TRACK_RECORD = (1 << 3)
} PulseMixerTrackFlags;

/* PulseMixerTrack */

#define PULSE_TYPE_MIXER_TRACK \
  (pulse_mixer_track_get_type ())
#define PULSE_MIXER_TRACK(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST ((obj), PULSE_TYPE_MIXER_TRACK, PulseMixerTrack))
#define PULSE_MIXER_TRACK_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST ((klass), PULSE_TYPE_MIXER_TRACK, PulseMixerTrackClass))
#define PULSE_IS_MIXER_TRACK(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), PULSE_TYPE_MIXER_TRACK))
#define PULSE_IS_MIXER_TRACK_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE ((klass), PULSE_TYPE_MIXER_TRACK))

#define PULSE_MIXER_TRACK_HAS_FLAG(track, flag) \
  ((PULSE_MIXER_TRACK (track)->flags & (flag)) != 0)

typedef struct _PulseMixerTrack {
  GObject parent;

  gchar *label;
  gchar *name;
  guint32 index;

  PulseMixerTrackFlags flags;
  gint num_channels;
  gint min_volume;
  gint max_volume;
  gint volumes[PA_CHANNELS_MAX];
  gboolean muted;

  pa_cvolume pa_volume;
  pa_channel_map channel_map;
} PulseMixerTrack;

typedef struct _PulseMixerTrackClass {
  GObjectClass parent_class;
} PulseMixerTrackClass;

GType pulse_mixer_track_get_type (void);

/* PulseMixerOptions (subclass of PulseMixerTrack for multi-option controls) */

#define PULSE_TYPE_MIXER_OPTIONS \
  (pulse_mixer_options_get_type ())
#define PULSE_MIXER_OPTIONS(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST ((obj), PULSE_TYPE_MIXER_OPTIONS, PulseMixerOptions))
#define PULSE_MIXER_OPTIONS_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST ((klass), PULSE_TYPE_MIXER_OPTIONS, PulseMixerOptionsClass))
#define PULSE_IS_MIXER_OPTIONS(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), PULSE_TYPE_MIXER_OPTIONS))
#define PULSE_IS_MIXER_OPTIONS_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE ((klass), PULSE_TYPE_MIXER_OPTIONS))

typedef struct _PulseMixerOptions {
  PulseMixerTrack parent;

  GList *values;
  gchar *active_option;
} PulseMixerOptions;

typedef struct _PulseMixerOptionsClass {
  PulseMixerTrackClass parent_class;
} PulseMixerOptionsClass;

GType pulse_mixer_options_get_type (void);

/* PulseMixer */

#define PULSE_TYPE_MIXER \
  (pulse_mixer_get_type ())
#define PULSE_MIXER(obj) \
  (G_TYPE_CHECK_INSTANCE_CAST ((obj), PULSE_TYPE_MIXER, PulseMixer))
#define PULSE_MIXER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_CAST ((klass), PULSE_TYPE_MIXER, PulseMixerClass))
#define PULSE_IS_MIXER(obj) \
  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), PULSE_TYPE_MIXER))
#define PULSE_IS_MIXER_CLASS(klass) \
  (G_TYPE_CHECK_CLASS_TYPE ((klass), PULSE_TYPE_MIXER))

typedef struct _PulseMixer PulseMixer;
typedef struct _PulseMixerClass PulseMixerClass;

struct _PulseMixerClass {
  GObjectClass parent_class;
};

GType        pulse_mixer_get_type      (void);
PulseMixer * pulse_mixer_new           (void);

gboolean     pulse_mixer_is_connected  (PulseMixer        *mixer);
const GList *pulse_mixer_list_tracks   (PulseMixer        *mixer);

void         pulse_mixer_get_volume    (PulseMixer        *mixer,
                                        PulseMixerTrack   *track,
                                        gint              *volumes);
void         pulse_mixer_set_volume    (PulseMixer        *mixer,
                                        PulseMixerTrack   *track,
                                        const gint        *volumes);
void         pulse_mixer_set_mute      (PulseMixer        *mixer,
                                        PulseMixerTrack   *track,
                                        gboolean           mute);
void         pulse_mixer_set_record    (PulseMixer        *mixer,
                                        PulseMixerTrack   *track,
                                        gboolean           record);

const gchar *pulse_mixer_get_option    (PulseMixer        *mixer,
                                        PulseMixerOptions *opts);
void         pulse_mixer_set_option    (PulseMixer        *mixer,
                                        PulseMixerOptions *opts,
                                        const gchar       *value);

G_END_DECLS

#endif /* __GVC_PULSE_MIXER_H__ */
