/*
 * Copyright (C) 2003-2004 the Gstreamer project
 * 	Julien Moutte <julien@moutte.net>
 *      Ronald Bultje <rbultje@ronald.bitfreak.net>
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
 *
 * The Totem project hereby grant permission for non-gpl compatible GStreamer
 * plugins to be used and distributed together with GStreamer and Totem. This
 * permission are above and beyond the permissions granted by the GPL license
 * Totem is covered by.
 *
 * Monday 7th February 2005: Christian Schaller: Add excemption clause.
 * See license_change file for details.
 *
 */

#include <config.h>

#ifdef HAVE_NVTV
#include <nvtv_simple.h>
#endif

/* GStreamer 1.0 */
#include <gst/gst.h>
#include <gst/video/video.h>
#include <gst/video/videooverlay.h>
#include <gst/video/navigation.h>
#include <gst/video/colorbalance.h>
#include <gst/audio/streamvolume.h>
#include <gst/tag/tag.h>
#include <gst/pbutils/pbutils.h>

/* system */
#include <math.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* gtk+/gnome */
#include <gdk/gdkx.h>
#include <gtk/gtk.h>
#include <glib/gi18n.h>
#include <gconf/gconf-client.h>

#include "bacon-video-widget.h"
#include "baconvideowidget-marshal.h"
#include "video-utils.h"
#include "gstscreenshot.h"

#define DEFAULT_HEIGHT 180
#define DEFAULT_WIDTH  240

/* GStreamer 1.0 playbin flags */
typedef enum {
  GST_PLAY_FLAG_VIDEO             = (1 << 0),
  GST_PLAY_FLAG_AUDIO             = (1 << 1),
  GST_PLAY_FLAG_TEXT              = (1 << 2),
  GST_PLAY_FLAG_VIS               = (1 << 3),
  GST_PLAY_FLAG_SOFT_VOLUME       = (1 << 4),
  GST_PLAY_FLAG_NATIVE_AUDIO      = (1 << 5),
  GST_PLAY_FLAG_NATIVE_VIDEO      = (1 << 6),
  GST_PLAY_FLAG_DOWNLOAD          = (1 << 7),
  GST_PLAY_FLAG_BUFFERING         = (1 << 8),
  GST_PLAY_FLAG_DEINTERLACE       = (1 << 9),
  GST_PLAY_FLAG_SOFT_COLORBALANCE = (1 << 10)
} GstPlayFlags;

/* Signals */
enum
{
  SIGNAL_ERROR,
  SIGNAL_EOS,
  SIGNAL_REDIRECT,
  SIGNAL_TITLE_CHANGE,
  SIGNAL_CHANNELS_CHANGE,
  SIGNAL_TICK,
  SIGNAL_GOT_METADATA,
  SIGNAL_BUFFERING,
  SIGNAL_SPEED_WARNING,
  LAST_SIGNAL
};

/* Properties */
enum
{
  PROP_0,
  PROP_LOGO_MODE,
  PROP_POSITION,
  PROP_STREAM_LENGTH,
  PROP_PLAYING,
  PROP_SEEKABLE,
  PROP_SHOWCURSOR,
  PROP_MEDIADEV,
  PROP_SHOW_VISUALS
};

static const char *video_props_str[4] = {
  GCONF_PREFIX "/brightness",
  GCONF_PREFIX "/contrast",
  GCONF_PREFIX "/saturation",
  GCONF_PREFIX "/hue"
};

struct BaconVideoWidgetPrivate
{
  BvwUseType use_type;

  GstElement *play;
  GstBus *bus;
  guint bus_watch_id;
  guint update_id;

  GMutex overlay_lock;
  GstVideoOverlay *overlay;
  guintptr window_handle;

  GdkPixbuf *logo_pixbuf;

  gboolean media_has_video;
  gboolean media_has_audio;
  gboolean seekable;
  gboolean deinterlace;
  BaconVideoWidgetAspectRatio ratio_type;

  gint64 stream_length;       /* milliseconds */
  gint64 current_time_nanos;
  gint64 current_time;        /* milliseconds */
  float current_position;

  GstTagList *tagcache;

  char *last_error_message;
  gboolean got_redirect;

  GdkWindow *video_window;
  GtkAllocation video_window_allocation;

  /* Visual effects */
  GList *vis_plugins_list;
  gboolean show_vfx;
  VisualsQuality visq;
  char *vis_element_name;

  /* Other state */
  gboolean logo_mode;
  gboolean cursor_shown;
  gboolean fullscreen_mode;
  gboolean auto_resize;

  gint video_width;
  gint video_height;
  gdouble video_fps;

  guint init_width;
  guint init_height;

  char *mrl;
  char *media_device;
  char *video_device;

  BaconVideoWidgetAudioOutType speakersetup;
  TvOutType tv_out_type;
  gint connection_speed;

  GConfClient *gc;
};

static void bacon_video_widget_set_property (GObject *object,
                                             guint property_id,
                                             const GValue *value,
                                             GParamSpec *pspec);
static void bacon_video_widget_get_property (GObject *object,
                                             guint property_id,
                                             GValue *value,
                                             GParamSpec *pspec);
static void bacon_video_widget_dispose      (GObject *object);
static void bacon_video_widget_finalize     (GObject *object);

static guint bvw_table_signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE (BaconVideoWidget, bacon_video_widget, GTK_TYPE_BOX)

/* ============================================================= */
/*                                                               */
/*                      Internal Helpers                         */
/*                                                               */
/* ============================================================= */

static gboolean
bvw_has_active_video (BaconVideoWidget *bvw)
{
  GstState state = GST_STATE_NULL;

  if (bvw->priv->play == NULL || bvw->priv->logo_mode)
    return FALSE;

  gst_element_get_state (bvw->priv->play, &state, NULL, 0);
  if (state < GST_STATE_PAUSED)
    return FALSE;

  return (bvw->priv->media_has_video ||
          (bvw->priv->show_vfx && bvw->priv->vis_element_name != NULL));
}

static void
get_media_size (BaconVideoWidget *bvw, gint *width, gint *height)
{
  if (bvw_has_active_video (bvw) &&
      bvw->priv->video_width > 0 && bvw->priv->video_height > 0) {
    *width = bvw->priv->video_width;
    *height = bvw->priv->video_height;
  } else if (bvw->priv->logo_pixbuf != NULL) {
    *width = gdk_pixbuf_get_width (bvw->priv->logo_pixbuf);
    *height = gdk_pixbuf_get_height (bvw->priv->logo_pixbuf);
  } else {
    *width = (gint) bvw->priv->init_width;
    *height = (gint) bvw->priv->init_height;
  }
}

static void
shrink_toplevel (BaconVideoWidget *bvw)
{
  GtkWidget *toplevel, *widget;

  widget = GTK_WIDGET (bvw);
  toplevel = gtk_widget_get_toplevel (widget);
  if (toplevel != widget && GTK_IS_WINDOW (toplevel))
    gtk_window_resize (GTK_WINDOW (toplevel), 1, 1);
}

static GstNavigation *
bvw_get_navigation (BaconVideoWidget *bvw)
{
  GstNavigation *nav = NULL;

  g_mutex_lock (&bvw->priv->overlay_lock);
  if (bvw->priv->overlay != NULL && GST_IS_NAVIGATION (bvw->priv->overlay))
    nav = GST_NAVIGATION (g_object_ref (bvw->priv->overlay));
  g_mutex_unlock (&bvw->priv->overlay_lock);

  if (nav == NULL && bvw->priv->play != NULL) {
    if (GST_IS_NAVIGATION (bvw->priv->play)) {
      nav = GST_NAVIGATION (g_object_ref (bvw->priv->play));
    } else {
      GstElement *videosink = NULL;
      g_object_get (bvw->priv->play, "video-sink", &videosink, NULL);
      if (videosink != NULL) {
        if (GST_IS_NAVIGATION (videosink)) {
          nav = GST_NAVIGATION (g_object_ref (videosink));
        } else if (GST_IS_BIN (videosink)) {
          GstElement *el = gst_bin_get_by_interface (GST_BIN (videosink),
                                                     GST_TYPE_NAVIGATION);
          if (el != NULL)
            nav = GST_NAVIGATION (el);
        }
        gst_object_unref (videosink);
      }
    }
  }

  return nav;
}

static char *
bvw_mrl_to_uri (const char *mrl)
{
  char *uri;

  if (mrl == NULL)
    return NULL;

  if (gst_uri_is_valid (mrl))
    return g_strdup (mrl);

  if (g_path_is_absolute (mrl)) {
    uri = gst_filename_to_uri (mrl, NULL);
  } else {
    char *cwd = g_get_current_dir ();
    char *abs_path = g_build_filename (cwd, mrl, NULL);
    uri = gst_filename_to_uri (abs_path, NULL);
    g_free (abs_path);
    g_free (cwd);
  }

  return uri ? uri : g_strdup (mrl);
}

static void
bvw_update_duration_and_seekable (BaconVideoWidget *bvw)
{
  gint64 duration = GST_CLOCK_TIME_NONE;
  GstQuery *query;

  if (bvw->priv->play == NULL)
    return;

  if (gst_element_query_duration (bvw->priv->play, GST_FORMAT_TIME, &duration) &&
      GST_CLOCK_TIME_IS_VALID (duration)) {
    bvw->priv->stream_length = duration / GST_MSECOND;
  }

  query = gst_query_new_seeking (GST_FORMAT_TIME);
  if (gst_element_query (bvw->priv->play, query)) {
    gboolean seekable = FALSE;
    gst_query_parse_seeking (query, NULL, &seekable, NULL, NULL);
    bvw->priv->seekable = seekable;
  } else {
    bvw->priv->seekable = (bvw->priv->stream_length > 0);
  }
  gst_query_unref (query);
}

static void
bvw_update_stream_info (BaconVideoWidget *bvw)
{
  gint n_video = 0, n_audio = 0;

  if (bvw->priv->play == NULL)
    return;

  g_object_get (bvw->priv->play,
                "n-video", &n_video,
                "n-audio", &n_audio,
                NULL);

  bvw->priv->media_has_video = (n_video > 0);
  bvw->priv->media_has_audio = (n_audio > 0);

  if (n_video > 0) {
    GstPad *videopad = NULL;

    g_signal_emit_by_name (bvw->priv->play, "get-video-pad", 0, &videopad);
    if (videopad != NULL) {
      GstCaps *caps = gst_pad_get_current_caps (videopad);
      if (caps != NULL) {
        GstVideoInfo vinfo;

        if (gst_video_info_from_caps (&vinfo, caps)) {
          gint w = GST_VIDEO_INFO_WIDTH (&vinfo);
          gint h = GST_VIDEO_INFO_HEIGHT (&vinfo);
          gint par_n = GST_VIDEO_INFO_PAR_N (&vinfo);
          gint par_d = GST_VIDEO_INFO_PAR_D (&vinfo);
          gint fps_n = GST_VIDEO_INFO_FPS_N (&vinfo);
          gint fps_d = GST_VIDEO_INFO_FPS_D (&vinfo);

          if (par_n > 0 && par_d > 0) {
            if (par_n > par_d)
              w = (gint) ((gdouble) w * par_n / par_d + 0.5);
            else if (par_d > par_n)
              h = (gint) ((gdouble) h * par_d / par_n + 0.5);
          }

          bvw->priv->video_width = w;
          bvw->priv->video_height = h;
          bvw->priv->video_fps = (fps_d > 0)
            ? ((gdouble) fps_n / (gdouble) fps_d)
            : 0.0;

          if (GTK_WIDGET_REALIZED (GTK_WIDGET (bvw))) {
            if (bvw->priv->auto_resize && !bvw->priv->fullscreen_mode &&
                w > 0 && h > 0) {
              shrink_toplevel (bvw);
              totem_widget_set_preferred_size (GTK_WIDGET (bvw), w, h);
            } else {
              gtk_widget_queue_resize (GTK_WIDGET (bvw));
            }
          }
        }
        gst_caps_unref (caps);
      }
      gst_object_unref (videopad);
    }
  } else if (bvw->priv->show_vfx && bvw->priv->vis_element_name != NULL) {
    switch (bvw->priv->visq) {
      case VISUAL_SMALL:
        bvw->priv->video_width = 200;
        bvw->priv->video_height = 150;
        break;
      case VISUAL_NORMAL:
        bvw->priv->video_width = 320;
        bvw->priv->video_height = 240;
        break;
      case VISUAL_LARGE:
        bvw->priv->video_width = 640;
        bvw->priv->video_height = 480;
        break;
      case VISUAL_EXTRA_LARGE:
        bvw->priv->video_width = 800;
        bvw->priv->video_height = 600;
        break;
      default:
        bvw->priv->video_width = 320;
        bvw->priv->video_height = 240;
        break;
    }
  }

  bvw_update_duration_and_seekable (bvw);
}

static void
got_time_tick (BaconVideoWidget *bvw, gint64 time_nanos)
{
  if (bvw->priv->logo_mode)
    return;

  bvw->priv->current_time_nanos = time_nanos;
  bvw->priv->current_time = time_nanos / GST_MSECOND;

  if (bvw->priv->stream_length <= 0)
    bvw->priv->current_position = 0.0f;
  else
    bvw->priv->current_position =
      CLAMP ((float) bvw->priv->current_time / (float) bvw->priv->stream_length,
             0.0f, 1.0f);

  g_signal_emit (G_OBJECT (bvw),
                 bvw_table_signals[SIGNAL_TICK], 0,
                 bvw->priv->current_time,
                 bvw->priv->stream_length,
                 bvw->priv->current_position,
                 bacon_video_widget_is_seekable (bvw));
}

static gboolean
bvw_query_timeout (gpointer data)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (data);
  gint64 pos = GST_CLOCK_TIME_NONE;

  if (bvw->priv->play == NULL)
    return FALSE;

  bvw_update_duration_and_seekable (bvw);

  if (gst_element_query_position (bvw->priv->play, GST_FORMAT_TIME, &pos) &&
      GST_CLOCK_TIME_IS_VALID (pos)) {
    got_time_tick (bvw, pos);
  }

  return TRUE;
}

static void
bvw_stop_timer (BaconVideoWidget *bvw)
{
  if (bvw->priv->update_id != 0) {
    g_source_remove (bvw->priv->update_id);
    bvw->priv->update_id = 0;
  }
}

static void
bvw_reset_media_state (BaconVideoWidget *bvw)
{
  bvw->priv->media_has_video = FALSE;
  bvw->priv->media_has_audio = FALSE;
  bvw->priv->seekable = FALSE;
  bvw->priv->stream_length = 0;
  bvw->priv->current_time_nanos = 0;
  bvw->priv->current_time = 0;
  bvw->priv->current_position = 0.0f;
  bvw->priv->video_width = 0;
  bvw->priv->video_height = 0;
  bvw->priv->video_fps = 0.0;

  if (bvw->priv->tagcache != NULL) {
    gst_tag_list_unref (bvw->priv->tagcache);
    bvw->priv->tagcache = NULL;
  }
}

static gint
bvw_error_code_from_gst (GError *gst_error)
{
  if (gst_error == NULL)
    return BVW_ERROR_GENERIC;

  if (gst_error->domain == GST_RESOURCE_ERROR) {
    switch (gst_error->code) {
      case GST_RESOURCE_ERROR_NOT_FOUND:
        return BVW_ERROR_FILE_NOT_FOUND;
      case GST_RESOURCE_ERROR_OPEN_READ:
      case GST_RESOURCE_ERROR_OPEN_WRITE:
      case GST_RESOURCE_ERROR_OPEN_READ_WRITE:
        return BVW_ERROR_FILE_PERMISSION;
      case GST_RESOURCE_ERROR_BUSY:
        return BVW_ERROR_AUDIO_BUSY;
      case GST_RESOURCE_ERROR_READ:
        return BVW_ERROR_READ_ERROR;
      default:
        return BVW_ERROR_FILE_GENERIC;
    }
  } else if (gst_error->domain == GST_STREAM_ERROR) {
    switch (gst_error->code) {
      case GST_STREAM_ERROR_CODEC_NOT_FOUND:
      case GST_STREAM_ERROR_TYPE_NOT_FOUND:
        return BVW_ERROR_CODEC_NOT_HANDLED;
      case GST_STREAM_ERROR_DECRYPT:
      case GST_STREAM_ERROR_DECRYPT_NOKEY:
        return BVW_ERROR_FILE_ENCRYPTED;
      default:
        return BVW_ERROR_BROKEN_FILE;
    }
  } else if (gst_error->domain == GST_CORE_ERROR) {
    if (gst_error->code == GST_CORE_ERROR_MISSING_PLUGIN)
      return BVW_ERROR_NO_PLUGIN_FOR_FILE;
  }

  return BVW_ERROR_GENERIC;
}

static GstBusSyncReply
bvw_bus_sync_handler (GstBus *bus, GstMessage *message, gpointer user_data)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (user_data);

  if (!gst_is_video_overlay_prepare_window_handle_message (message))
    return GST_BUS_PASS;

  g_mutex_lock (&bvw->priv->overlay_lock);
  g_clear_object (&bvw->priv->overlay);
  if (GST_IS_VIDEO_OVERLAY (GST_MESSAGE_SRC (message))) {
    bvw->priv->overlay = GST_VIDEO_OVERLAY (g_object_ref (GST_MESSAGE_SRC (message)));
    if (bvw->priv->window_handle != 0) {
      gst_video_overlay_set_window_handle (bvw->priv->overlay,
                                           bvw->priv->window_handle);
    }
  }
  g_mutex_unlock (&bvw->priv->overlay_lock);

  gst_message_unref (message);
  return GST_BUS_DROP;
}

static gboolean
bvw_bus_message_cb (GstBus *bus, GstMessage *message, gpointer user_data)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (user_data);

  switch (GST_MESSAGE_TYPE (message)) {
    case GST_MESSAGE_EOS:
      bvw_stop_timer (bvw);
      if (!bvw->priv->got_redirect) {
        if (bvw->priv->play != NULL)
          gst_element_set_state (bvw->priv->play, GST_STATE_READY);
        g_signal_emit (G_OBJECT (bvw), bvw_table_signals[SIGNAL_EOS], 0);
      }
      break;

    case GST_MESSAGE_ERROR: {
      GError *err = NULL;
      gchar *debug = NULL;
      const char *msg;
      gboolean emit = TRUE;

      gst_message_parse_error (message, &err, &debug);
      msg = (err != NULL && err->message != NULL)
        ? err->message
        : _("An unknown error occurred");

      if (bvw->priv->last_error_message != NULL &&
          g_ascii_strcasecmp (msg, bvw->priv->last_error_message) == 0) {
        emit = FALSE;
      }

      if (emit) {
        g_free (bvw->priv->last_error_message);
        bvw->priv->last_error_message = g_strdup (msg);
        g_signal_emit (G_OBJECT (bvw),
                       bvw_table_signals[SIGNAL_ERROR], 0,
                       msg, TRUE, FALSE);
      }

      g_clear_error (&err);
      g_free (debug);
      break;
    }

    case GST_MESSAGE_WARNING: {
      GError *err = NULL;
      gchar *debug = NULL;

      gst_message_parse_warning (message, &err, &debug);
      g_warning ("GStreamer warning: %s (%s)",
                 (err != NULL && err->message != NULL) ? err->message : "",
                 debug ? debug : "");
      g_clear_error (&err);
      g_free (debug);
      break;
    }

    case GST_MESSAGE_TAG: {
      GstTagList *tag_list = NULL;
      GstTagList *merged;

      gst_message_parse_tag (message, &tag_list);
      if (tag_list != NULL) {
        merged = gst_tag_list_merge (bvw->priv->tagcache, tag_list,
                                     GST_TAG_MERGE_REPLACE);
        gst_tag_list_unref (tag_list);
        if (bvw->priv->tagcache != NULL)
          gst_tag_list_unref (bvw->priv->tagcache);
        bvw->priv->tagcache = merged;

        g_signal_emit (G_OBJECT (bvw),
                       bvw_table_signals[SIGNAL_GOT_METADATA], 0);
      }
      break;
    }

    case GST_MESSAGE_BUFFERING: {
      gint percent = 0;

      gst_message_parse_buffering (message, &percent);
      g_signal_emit (G_OBJECT (bvw),
                     bvw_table_signals[SIGNAL_BUFFERING], 0,
                     CLAMP (percent, 0, 100));
      break;
    }

    case GST_MESSAGE_STATE_CHANGED: {
      GstState old_state, new_state, pending;

      if (GST_MESSAGE_SRC (message) != GST_OBJECT (bvw->priv->play))
        break;

      gst_message_parse_state_changed (message, &old_state, &new_state, &pending);

      if (old_state == GST_STATE_PLAYING && new_state != GST_STATE_PLAYING) {
        bvw_stop_timer (bvw);
      } else if (new_state == GST_STATE_PLAYING) {
        bvw_stop_timer (bvw);
        bvw->priv->update_id =
          g_timeout_add (200, bvw_query_timeout, bvw);
      }

      if (old_state <= GST_STATE_READY && new_state >= GST_STATE_PAUSED) {
        bvw_update_stream_info (bvw);
        g_signal_emit (G_OBJECT (bvw),
                       bvw_table_signals[SIGNAL_GOT_METADATA], 0);
        g_signal_emit (G_OBJECT (bvw),
                       bvw_table_signals[SIGNAL_CHANNELS_CHANGE], 0);
      } else if (new_state <= GST_STATE_READY && old_state >= GST_STATE_PAUSED) {
        bvw_reset_media_state (bvw);
      }
      break;
    }

    case GST_MESSAGE_DURATION_CHANGED:
      bvw_update_duration_and_seekable (bvw);
      break;

    case GST_MESSAGE_ASYNC_DONE:
      bvw_update_stream_info (bvw);
      g_signal_emit (G_OBJECT (bvw),
                     bvw_table_signals[SIGNAL_GOT_METADATA], 0);
      g_signal_emit (G_OBJECT (bvw),
                     bvw_table_signals[SIGNAL_CHANNELS_CHANGE], 0);
      break;

    case GST_MESSAGE_ELEMENT: {
      const GstStructure *s = gst_message_get_structure (message);
      if (s != NULL && gst_structure_has_name (s, "redirect")) {
        const gchar *new_location = gst_structure_get_string (s, "new-location");
        if (new_location != NULL) {
          bvw->priv->got_redirect = TRUE;
          g_signal_emit (G_OBJECT (bvw),
                         bvw_table_signals[SIGNAL_REDIRECT], 0,
                         new_location);
        }
      }
      break;
    }

    default:
      break;
  }

  return TRUE;
}

static void
got_source (GObject *play, GParamSpec *pspec, BaconVideoWidget *bvw)
{
  GObject *source = NULL;
  GObjectClass *klass;

  if (bvw->priv->tagcache != NULL) {
    gst_tag_list_unref (bvw->priv->tagcache);
    bvw->priv->tagcache = NULL;
  }

  if (bvw->priv->media_device == NULL)
    return;

  g_object_get (play, "source", &source, NULL);
  if (source == NULL)
    return;

  klass = G_OBJECT_GET_CLASS (source);
  if (g_object_class_find_property (klass, "device") != NULL) {
    g_object_set (source, "device", bvw->priv->media_device, NULL);
  }

  g_object_unref (source);
}

static void
bvw_setup_vis (BaconVideoWidget *bvw)
{
  gint flags = 0;

  if (bvw->priv->play == NULL || bvw->priv->use_type != BVW_USE_TYPE_VIDEO)
    return;

  g_object_get (bvw->priv->play, "flags", &flags, NULL);

  if (bvw->priv->show_vfx) {
    flags |= GST_PLAY_FLAG_VIS;
    if (bvw->priv->vis_element_name != NULL) {
      GstElement *vis = gst_element_factory_make (bvw->priv->vis_element_name,
                                                  "vis_plugin_element");
      if (vis != NULL) {
        gst_object_ref_sink (vis);
        g_object_set (bvw->priv->play, "vis-plugin", vis, NULL);
        gst_object_unref (vis);
      }
    }
  } else {
    flags &= ~GST_PLAY_FLAG_VIS;
    g_object_set (bvw->priv->play, "vis-plugin", NULL, NULL);
  }

  g_object_set (bvw->priv->play, "flags", flags, NULL);
}

static GstColorBalanceChannel *
bvw_find_color_balance_channel (GstColorBalance *balance,
                                BaconVideoWidgetVideoProperty type)
{
  const GList *channels_list;
  const char *needle = NULL;

  switch (type) {
    case BVW_VIDEO_BRIGHTNESS:
      needle = "BRIGHTNESS";
      break;
    case BVW_VIDEO_CONTRAST:
      needle = "CONTRAST";
      break;
    case BVW_VIDEO_SATURATION:
      needle = "SATURATION";
      break;
    case BVW_VIDEO_HUE:
      needle = "HUE";
      break;
    default:
      return NULL;
  }

  channels_list = gst_color_balance_list_channels (balance);
  for (; channels_list != NULL; channels_list = channels_list->next) {
    GstColorBalanceChannel *channel = channels_list->data;

    if (channel != NULL && channel->label != NULL &&
        g_strrstr (channel->label, needle) != NULL) {
      return g_object_ref (channel);
    }
  }

  return NULL;
}

static void
bvw_apply_video_property (BaconVideoWidget *bvw,
                          BaconVideoWidgetVideoProperty type,
                          int value)
{
  if (bvw->priv->play != NULL && GST_IS_COLOR_BALANCE (bvw->priv->play)) {
    GstColorBalance *balance = GST_COLOR_BALANCE (bvw->priv->play);
    GstColorBalanceChannel *channel = bvw_find_color_balance_channel (balance, type);

    if (channel != NULL) {
      if (channel->max_value > channel->min_value) {
        int i_value = (int) ((gdouble) value *
                             ((gdouble) channel->max_value - channel->min_value) / 65535.0 +
                             channel->min_value);
        gst_color_balance_set_value (balance, channel, i_value);
      }
      g_object_unref (channel);
    }
  }
}

/* ============================================================= */
/*                                                               */
/*                      GtkWidget Methods                        */
/*                                                               */
/* ============================================================= */

static void
bacon_video_widget_realize (GtkWidget *widget)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);
  GdkWindowAttr attributes;
  gint attributes_mask, w, h;
  guintptr handle;

  /* Creating our widget's window */
  attributes.window_type = GDK_WINDOW_CHILD;
  attributes.x = widget->allocation.x;
  attributes.y = widget->allocation.y;
  attributes.width = MAX (1, widget->allocation.width);
  attributes.height = MAX (1, widget->allocation.height);
  attributes.wclass = GDK_INPUT_OUTPUT;
  attributes.visual = gtk_widget_get_visual (widget);
  attributes.colormap = gtk_widget_get_colormap (widget);
  attributes.event_mask = gtk_widget_get_events (widget);
  attributes.event_mask |= GDK_EXPOSURE_MASK |
                           GDK_POINTER_MOTION_MASK |
                           GDK_BUTTON_PRESS_MASK |
                           GDK_BUTTON_RELEASE_MASK |
                           GDK_KEY_PRESS_MASK;
  attributes_mask = GDK_WA_X | GDK_WA_Y | GDK_WA_VISUAL | GDK_WA_COLORMAP;

  widget->window = gdk_window_new (gtk_widget_get_parent_window (widget),
                                   &attributes, attributes_mask);
  gdk_window_set_user_data (widget->window, widget);
  gdk_window_show (widget->window);

  /* Creating our video window */
  attributes.window_type = GDK_WINDOW_CHILD;
  attributes.x = 0;
  attributes.y = 0;
  attributes.width = MAX (1, widget->allocation.width);
  attributes.height = MAX (1, widget->allocation.height);
  attributes.wclass = GDK_INPUT_OUTPUT;
  attributes.event_mask = gtk_widget_get_events (widget);
  attributes.event_mask |= GDK_EXPOSURE_MASK |
                           GDK_POINTER_MOTION_MASK |
                           GDK_BUTTON_PRESS_MASK |
                           GDK_BUTTON_RELEASE_MASK |
                           GDK_KEY_PRESS_MASK;
  attributes_mask = GDK_WA_X | GDK_WA_Y;

  bvw->priv->video_window = gdk_window_new (widget->window,
                                            &attributes, attributes_mask);
  gdk_window_set_user_data (bvw->priv->video_window, widget);
  gdk_window_show (bvw->priv->video_window);

  handle = (guintptr) GDK_WINDOW_XID (bvw->priv->video_window);
  g_mutex_lock (&bvw->priv->overlay_lock);
  bvw->priv->window_handle = handle;
  if (bvw->priv->overlay != NULL)
    gst_video_overlay_set_window_handle (bvw->priv->overlay, handle);
  g_mutex_unlock (&bvw->priv->overlay_lock);

  widget->style = gtk_style_attach (widget->style, widget->window);
  gtk_style_set_background (widget->style, widget->window, GTK_STATE_NORMAL);

  GTK_WIDGET_SET_FLAGS (widget, GTK_REALIZED);

  /* nice hack to show the logo fullsize, while still being resizable */
  get_media_size (bvw, &w, &h);
  totem_widget_set_preferred_size (widget, w, h);

#ifdef HAVE_NVTV
  if (!(nvtv_simple_init () && nvtv_enable_autoresize (TRUE))) {
    nvtv_simple_enable (FALSE);
  }
#endif
}

static void
bacon_video_widget_unrealize (GtkWidget *widget)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);

#ifdef HAVE_NVTV
  nvtv_simple_exit ();
#endif

  g_mutex_lock (&bvw->priv->overlay_lock);
  bvw->priv->window_handle = 0;
  if (bvw->priv->overlay != NULL)
    gst_video_overlay_set_window_handle (bvw->priv->overlay, 0);
  g_mutex_unlock (&bvw->priv->overlay_lock);

  if (bvw->priv->video_window != NULL) {
    gdk_window_set_user_data (bvw->priv->video_window, NULL);
    gdk_window_destroy (bvw->priv->video_window);
    bvw->priv->video_window = NULL;
  }

  if (GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->unrealize != NULL)
    GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->unrealize (widget);
}

static gboolean
bacon_video_widget_expose_event (GtkWidget *widget, GdkEventExpose *event)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);

  if (event != NULL && event->count > 0)
    return TRUE;

  if (!GTK_WIDGET_DRAWABLE (widget) || bvw->priv->video_window == NULL)
    return FALSE;

  gdk_draw_rectangle (widget->window, widget->style->black_gc, TRUE, 0, 0,
                      widget->allocation.width, widget->allocation.height);

  if (bvw_has_active_video (bvw)) {
    GstVideoOverlay *overlay = NULL;

    g_mutex_lock (&bvw->priv->overlay_lock);
    if (bvw->priv->overlay != NULL)
      overlay = GST_VIDEO_OVERLAY (g_object_ref (bvw->priv->overlay));
    g_mutex_unlock (&bvw->priv->overlay_lock);

    if (overlay != NULL) {
      gst_video_overlay_expose (overlay);
      g_object_unref (overlay);
    }
  } else if (bvw->priv->logo_pixbuf != NULL) {
    gint logo_w = gdk_pixbuf_get_width (bvw->priv->logo_pixbuf);
    gint logo_h = gdk_pixbuf_get_height (bvw->priv->logo_pixbuf);

    if (logo_w > 0 && logo_h > 0 &&
        widget->allocation.width > 0 && widget->allocation.height > 0) {
      gfloat ratio;
      gint width, height;
      GdkPixbuf *logo;

      if ((gfloat) widget->allocation.width / (gfloat) logo_w >
          (gfloat) widget->allocation.height / (gfloat) logo_h) {
        ratio = (gfloat) widget->allocation.height / (gfloat) logo_h;
      } else {
        ratio = (gfloat) widget->allocation.width / (gfloat) logo_w;
      }

      width = MAX (1, (gint) ((gfloat) logo_w * ratio));
      height = MAX (1, (gint) ((gfloat) logo_h * ratio));

      logo = gdk_pixbuf_scale_simple (bvw->priv->logo_pixbuf,
                                      width, height,
                                      GDK_INTERP_BILINEAR);
      if (logo != NULL) {
        gdk_draw_pixbuf (GDK_DRAWABLE (bvw->priv->video_window),
                         widget->style->fg_gc[0], logo,
                         0, 0, 0, 0, width, height,
                         GDK_RGB_DITHER_NONE, 0, 0);
        g_object_unref (logo);
      }
    }
  } else {
    gdk_draw_rectangle (bvw->priv->video_window, widget->style->black_gc, TRUE,
                        0, 0,
                        bvw->priv->video_window_allocation.width,
                        bvw->priv->video_window_allocation.height);
  }

  return TRUE;
}

static gboolean
bacon_video_widget_motion_notify (GtkWidget *widget, GdkEventMotion *event)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);

  if (bvw->priv->media_has_video) {
    GstNavigation *nav = bvw_get_navigation (bvw);
    if (nav != NULL) {
      gst_navigation_send_mouse_event (nav, "mouse-move", 0, event->x, event->y);
      g_object_unref (nav);
      return TRUE;
    }
  }

  if (GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->motion_notify_event != NULL)
    return GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->motion_notify_event (widget, event);

  return FALSE;
}

static gboolean
bacon_video_widget_button_press (GtkWidget *widget, GdkEventButton *event)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);

  if (bvw->priv->media_has_video) {
    GstNavigation *nav = bvw_get_navigation (bvw);
    if (nav != NULL) {
      gst_navigation_send_mouse_event (nav, "mouse-button-press",
                                       (gint) event->button, event->x, event->y);
      g_object_unref (nav);
      return TRUE;
    }
  }

  if (GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->button_press_event != NULL)
    return GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->button_press_event (widget, event);

  return FALSE;
}

static gboolean
bacon_video_widget_button_release (GtkWidget *widget, GdkEventButton *event)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);

  if (bvw->priv->media_has_video) {
    GstNavigation *nav = bvw_get_navigation (bvw);
    if (nav != NULL) {
      gst_navigation_send_mouse_event (nav, "mouse-button-release",
                                       (gint) event->button, event->x, event->y);
      g_object_unref (nav);
      return TRUE;
    }
  }

  if (GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->button_release_event != NULL)
    return GTK_WIDGET_CLASS (bacon_video_widget_parent_class)->button_release_event (widget, event);

  return FALSE;
}

static void
bacon_video_widget_size_request (GtkWidget *widget, GtkRequisition *requisition)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);

  requisition->width = (gint) bvw->priv->init_width;
  requisition->height = (gint) bvw->priv->init_height;
}

static void
bacon_video_widget_size_allocate (GtkWidget *widget, GtkAllocation *allocation)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (widget);

  g_return_if_fail (widget != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (widget));

  widget->allocation = *allocation;

  if (GTK_WIDGET_REALIZED (widget) && bvw->priv->video_window != NULL) {
    gfloat width, height, ratio;
    gint alloc_w = MAX (1, allocation->width);
    gint alloc_h = MAX (1, allocation->height);
    gint win_w, win_h;

    gdk_window_move_resize (widget->window,
                            allocation->x, allocation->y,
                            alloc_w, alloc_h);

    if (bvw_has_active_video (bvw) &&
        bvw->priv->video_width > 0 && bvw->priv->video_height > 0) {
      width = (gfloat) bvw->priv->video_width;
      height = (gfloat) bvw->priv->video_height;

      switch (bvw->priv->ratio_type) {
        case BVW_RATIO_SQUARE:
          width = height;
          break;
        case BVW_RATIO_FOURBYTHREE:
          width = height * 4.0f / 3.0f;
          break;
        case BVW_RATIO_ANAMORPHIC:
          width = height * 16.0f / 9.0f;
          break;
        case BVW_RATIO_DVB:
          width = height * 2.11f;
          break;
        case BVW_RATIO_AUTO:
        default:
          break;
      }
    } else if (bvw->priv->logo_pixbuf != NULL) {
      width = (gfloat) gdk_pixbuf_get_width (bvw->priv->logo_pixbuf);
      height = (gfloat) gdk_pixbuf_get_height (bvw->priv->logo_pixbuf);
    } else {
      width = (gfloat) bvw->priv->init_width;
      height = (gfloat) bvw->priv->init_height;
    }

    if (width <= 0.0f)
      width = (gfloat) DEFAULT_WIDTH;
    if (height <= 0.0f)
      height = (gfloat) DEFAULT_HEIGHT;

    if ((gfloat) alloc_w / width > (gfloat) alloc_h / height)
      ratio = (gfloat) alloc_h / height;
    else
      ratio = (gfloat) alloc_w / width;

    win_w = MAX (1, (gint) (width * ratio));
    win_h = MAX (1, (gint) (height * ratio));

    bvw->priv->video_window_allocation.width = win_w;
    bvw->priv->video_window_allocation.height = win_h;
    bvw->priv->video_window_allocation.x = (alloc_w - win_w) / 2;
    bvw->priv->video_window_allocation.y = (alloc_h - win_h) / 2;

    gdk_window_move_resize (bvw->priv->video_window,
                            bvw->priv->video_window_allocation.x,
                            bvw->priv->video_window_allocation.y,
                            win_w, win_h);
  }
}

/* ============================================================= */
/*                                                               */
/*                      GObject Lifecycle                        */
/*                                                               */
/* ============================================================= */

static void
bacon_video_widget_class_init (BaconVideoWidgetClass *klass)
{
  GObjectClass *object_class;
  GtkWidgetClass *widget_class;

  object_class = (GObjectClass *) klass;
  widget_class = (GtkWidgetClass *) klass;

  /* GtkWidget */
  widget_class->size_request = bacon_video_widget_size_request;
  widget_class->size_allocate = bacon_video_widget_size_allocate;
  widget_class->realize = bacon_video_widget_realize;
  widget_class->unrealize = bacon_video_widget_unrealize;
  widget_class->expose_event = bacon_video_widget_expose_event;
  widget_class->motion_notify_event = bacon_video_widget_motion_notify;
  widget_class->button_press_event = bacon_video_widget_button_press;
  widget_class->button_release_event = bacon_video_widget_button_release;

  /* GObject */
  object_class->set_property = bacon_video_widget_set_property;
  object_class->get_property = bacon_video_widget_get_property;
  object_class->dispose = bacon_video_widget_dispose;
  object_class->finalize = bacon_video_widget_finalize;

  /* Properties */
  g_object_class_install_property (object_class, PROP_LOGO_MODE,
                                   g_param_spec_boolean ("logo_mode", NULL,
                                                         NULL, FALSE,
                                                         G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_POSITION,
                                   g_param_spec_int ("position", NULL, NULL,
                                                     0, G_MAXINT, 0,
                                                     G_PARAM_READABLE));
  g_object_class_install_property (object_class, PROP_STREAM_LENGTH,
                                   g_param_spec_int64 ("stream_length", NULL,
                                                       NULL, 0, G_MAXINT64, 0,
                                                       G_PARAM_READABLE));
  g_object_class_install_property (object_class, PROP_PLAYING,
                                   g_param_spec_boolean ("playing", NULL,
                                                         NULL, FALSE,
                                                         G_PARAM_READABLE));
  g_object_class_install_property (object_class, PROP_SEEKABLE,
                                   g_param_spec_boolean ("seekable", NULL,
                                                         NULL, FALSE,
                                                         G_PARAM_READABLE));
  g_object_class_install_property (object_class, PROP_SHOWCURSOR,
                                   g_param_spec_boolean ("showcursor", NULL,
                                                         NULL, FALSE,
                                                         G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_MEDIADEV,
                                   g_param_spec_string ("mediadev", NULL,
                                                        NULL, NULL,
                                                        G_PARAM_WRITABLE));
  g_object_class_install_property (object_class, PROP_SHOW_VISUALS,
                                   g_param_spec_boolean ("showvisuals", NULL,
                                                         NULL, FALSE,
                                                         G_PARAM_WRITABLE));

  /* Signals */
  bvw_table_signals[SIGNAL_ERROR] =
    g_signal_new ("error",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, error),
                  NULL, NULL,
                  baconvideowidget_marshal_VOID__STRING_BOOLEAN_BOOLEAN,
                  G_TYPE_NONE, 3, G_TYPE_STRING,
                  G_TYPE_BOOLEAN, G_TYPE_BOOLEAN);

  bvw_table_signals[SIGNAL_EOS] =
    g_signal_new ("eos",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, eos),
                  NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);

  bvw_table_signals[SIGNAL_GOT_METADATA] =
    g_signal_new ("got-metadata",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, got_metadata),
                  NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);

  bvw_table_signals[SIGNAL_REDIRECT] =
    g_signal_new ("got-redirect",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, got_redirect),
                  NULL, NULL, g_cclosure_marshal_VOID__STRING,
                  G_TYPE_NONE, 1, G_TYPE_STRING);

  bvw_table_signals[SIGNAL_TITLE_CHANGE] =
    g_signal_new ("title-change",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, title_change),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__STRING,
                  G_TYPE_NONE, 1, G_TYPE_STRING);

  bvw_table_signals[SIGNAL_CHANNELS_CHANGE] =
    g_signal_new ("channels-change",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, channels_change),
                  NULL, NULL, g_cclosure_marshal_VOID__VOID, G_TYPE_NONE, 0);

  bvw_table_signals[SIGNAL_TICK] =
    g_signal_new ("tick",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, tick),
                  NULL, NULL,
                  baconvideowidget_marshal_VOID__INT64_INT64_FLOAT_BOOLEAN,
                  G_TYPE_NONE, 4, G_TYPE_INT64, G_TYPE_INT64, G_TYPE_FLOAT,
                  G_TYPE_BOOLEAN);

  bvw_table_signals[SIGNAL_BUFFERING] =
    g_signal_new ("buffering",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, buffering),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__INT, G_TYPE_NONE, 1, G_TYPE_INT);

  bvw_table_signals[SIGNAL_SPEED_WARNING] =
    g_signal_new ("speed-warning",
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (BaconVideoWidgetClass, speed_warning),
                  NULL, NULL,
                  g_cclosure_marshal_VOID__VOID,
                  G_TYPE_NONE, 0);
}

static void
bacon_video_widget_init (BaconVideoWidget *bvw)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  GTK_WIDGET_SET_FLAGS (GTK_WIDGET (bvw), GTK_CAN_FOCUS);
  GTK_WIDGET_SET_FLAGS (GTK_WIDGET (bvw), GTK_NO_WINDOW);
  GTK_WIDGET_UNSET_FLAGS (GTK_WIDGET (bvw), GTK_DOUBLE_BUFFERED);

  bvw->priv = g_new0 (BaconVideoWidgetPrivate, 1);
  g_mutex_init (&bvw->priv->overlay_lock);
  bvw->priv->init_width = DEFAULT_WIDTH;
  bvw->priv->init_height = DEFAULT_HEIGHT;
  bvw->priv->ratio_type = BVW_RATIO_AUTO;
}

static void
bacon_video_widget_dispose (GObject *object)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (object);

  if (bvw->priv != NULL) {
    bvw_stop_timer (bvw);

    if (bvw->priv->bus != NULL) {
      gst_bus_set_sync_handler (bvw->priv->bus, NULL, NULL, NULL);
      if (bvw->priv->bus_watch_id != 0) {
        g_source_remove (bvw->priv->bus_watch_id);
        bvw->priv->bus_watch_id = 0;
      }
      gst_object_unref (bvw->priv->bus);
      bvw->priv->bus = NULL;
    }

    if (bvw->priv->play != NULL) {
      gst_element_set_state (bvw->priv->play, GST_STATE_NULL);
      gst_object_unref (bvw->priv->play);
      bvw->priv->play = NULL;
    }

    g_mutex_lock (&bvw->priv->overlay_lock);
    g_clear_object (&bvw->priv->overlay);
    bvw->priv->window_handle = 0;
    g_mutex_unlock (&bvw->priv->overlay_lock);

    g_clear_object (&bvw->priv->logo_pixbuf);
    g_clear_object (&bvw->priv->gc);
  }

  G_OBJECT_CLASS (bacon_video_widget_parent_class)->dispose (object);
}

static void
bacon_video_widget_finalize (GObject *object)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (object);

  if (bvw->priv != NULL) {
    g_clear_pointer (&bvw->priv->media_device, g_free);
    g_clear_pointer (&bvw->priv->video_device, g_free);
    g_clear_pointer (&bvw->priv->mrl, g_free);
    g_clear_pointer (&bvw->priv->last_error_message, g_free);
    g_clear_pointer (&bvw->priv->vis_element_name, g_free);

    if (bvw->priv->vis_plugins_list != NULL) {
      g_list_free_full (bvw->priv->vis_plugins_list, g_free);
      bvw->priv->vis_plugins_list = NULL;
    }

    if (bvw->priv->tagcache != NULL) {
      gst_tag_list_unref (bvw->priv->tagcache);
      bvw->priv->tagcache = NULL;
    }

    g_mutex_clear (&bvw->priv->overlay_lock);
    g_free (bvw->priv);
    bvw->priv = NULL;
  }

  G_OBJECT_CLASS (bacon_video_widget_parent_class)->finalize (object);
}

static void
bacon_video_widget_set_property (GObject *object, guint property_id,
                                 const GValue *value, GParamSpec *pspec)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (object);

  switch (property_id) {
    case PROP_LOGO_MODE:
      bacon_video_widget_set_logo_mode (bvw, g_value_get_boolean (value));
      break;
    case PROP_SHOWCURSOR:
      bacon_video_widget_set_show_cursor (bvw, g_value_get_boolean (value));
      break;
    case PROP_MEDIADEV:
      bacon_video_widget_set_media_device (bvw, g_value_get_string (value));
      break;
    case PROP_SHOW_VISUALS:
      bacon_video_widget_set_show_visuals (bvw, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}

static void
bacon_video_widget_get_property (GObject *object, guint property_id,
                                 GValue *value, GParamSpec *pspec)
{
  BaconVideoWidget *bvw = BACON_VIDEO_WIDGET (object);

  switch (property_id) {
    case PROP_LOGO_MODE:
      g_value_set_boolean (value, bacon_video_widget_get_logo_mode (bvw));
      break;
    case PROP_POSITION:
      g_value_set_int (value, (gint) (bacon_video_widget_get_position (bvw) * 100.0f));
      break;
    case PROP_STREAM_LENGTH:
      g_value_set_int64 (value, bacon_video_widget_get_stream_length (bvw));
      break;
    case PROP_PLAYING:
      g_value_set_boolean (value, bacon_video_widget_is_playing (bvw));
      break;
    case PROP_SEEKABLE:
      g_value_set_boolean (value, bacon_video_widget_is_seekable (bvw));
      break;
    case PROP_SHOWCURSOR:
      g_value_set_boolean (value, bacon_video_widget_get_show_cursor (bvw));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
  }
}

/* ============================================================= */
/*                                                               */
/*                       Public Methods                          */
/*                                                               */
/* ============================================================= */

char *
bacon_video_widget_get_backend_name (BaconVideoWidget *bvw)
{
  guint major, minor, micro, nano;

  gst_version (&major, &minor, &micro, &nano);

  return g_strdup_printf ("GStreamer %u.%u.%u", major, minor, micro);
}

int
bacon_video_widget_get_subtitle (BaconVideoWidget *bvw)
{
  int subtitle = -1;

  g_return_val_if_fail (bvw != NULL, -2);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), -2);
  g_return_val_if_fail (bvw->priv->play != NULL, -2);

  g_object_get (G_OBJECT (bvw->priv->play), "current-text", &subtitle, NULL);

  if (subtitle == -1)
    subtitle = -2;

  return subtitle;
}

void
bacon_video_widget_set_subtitle (BaconVideoWidget *bvw, int subtitle)
{
  gint flags = 0;

  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (bvw->priv->play != NULL);

  g_object_get (G_OBJECT (bvw->priv->play), "flags", &flags, NULL);

  if (subtitle == -2) {
    flags &= ~GST_PLAY_FLAG_TEXT;
    subtitle = -1;
  } else {
    flags |= GST_PLAY_FLAG_TEXT;
    if (subtitle == -1)
      subtitle = 0;
  }

  g_object_set (G_OBJECT (bvw->priv->play),
                "flags", flags,
                "current-text", subtitle,
                NULL);
}

static GList *
get_stream_tag_list (BaconVideoWidget *bvw,
                     const gchar *count_prop,
                     const gchar *tags_signal,
                     const gchar *fallback_prefix)
{
  GList *ret = NULL;
  gint n_streams = 0, i;

  if (bvw->priv->play == NULL || bvw->priv->mrl == NULL)
    return NULL;

  g_object_get (G_OBJECT (bvw->priv->play), count_prop, &n_streams, NULL);
  for (i = 0; i < n_streams; i++) {
    GstTagList *tags = NULL;
    gchar *lang = NULL;

    g_signal_emit_by_name (bvw->priv->play, tags_signal, i, &tags);
    if (tags != NULL) {
      if (!gst_tag_list_get_string (tags, GST_TAG_LANGUAGE_NAME, &lang))
        gst_tag_list_get_string (tags, GST_TAG_LANGUAGE_CODE, &lang);
      gst_tag_list_unref (tags);
    }

    if (lang == NULL)
      lang = g_strdup_printf ("%s %d", fallback_prefix, i);

    ret = g_list_prepend (ret, lang);
  }

  return g_list_reverse (ret);
}

GList *
bacon_video_widget_get_subtitles (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, NULL);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), NULL);
  g_return_val_if_fail (bvw->priv->play != NULL, NULL);

  return get_stream_tag_list (bvw, "n-text", "get-text-tags", "TEXT");
}

GList *
bacon_video_widget_get_languages (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, NULL);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), NULL);
  g_return_val_if_fail (bvw->priv->play != NULL, NULL);

  return get_stream_tag_list (bvw, "n-audio", "get-audio-tags", "AUDIO");
}

int
bacon_video_widget_get_language (BaconVideoWidget *bvw)
{
  int language = -1;

  g_return_val_if_fail (bvw != NULL, -2);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), -2);
  g_return_val_if_fail (bvw->priv->play != NULL, -2);

  g_object_get (G_OBJECT (bvw->priv->play), "current-audio", &language, NULL);

  if (language == -1)
    language = -2;

  return language;
}

void
bacon_video_widget_set_language (BaconVideoWidget *bvw, int language)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (bvw->priv->play != NULL);

  if (language == -1)
    language = 0;
  else if (language == -2)
    language = -1;

  g_object_set (G_OBJECT (bvw->priv->play), "current-audio", language, NULL);
}

int
bacon_video_widget_get_connection_speed (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, 0);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), 0);

  return bvw->priv->connection_speed;
}

void
bacon_video_widget_set_connection_speed (BaconVideoWidget *bvw, int speed)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  bvw->priv->connection_speed = speed;
  if (bvw->priv->gc != NULL) {
    gconf_client_set_int (bvw->priv->gc,
                          GCONF_PREFIX "/connection_speed", speed, NULL);
  }
}

void
bacon_video_widget_set_deinterlacing (BaconVideoWidget *bvw,
                                      gboolean deinterlace)
{
  gint flags = 0;

  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  bvw->priv->deinterlace = deinterlace;
  if (bvw->priv->play != NULL) {
    g_object_get (bvw->priv->play, "flags", &flags, NULL);
    if (deinterlace)
      flags |= GST_PLAY_FLAG_DEINTERLACE;
    else
      flags &= ~GST_PLAY_FLAG_DEINTERLACE;
    g_object_set (bvw->priv->play, "flags", flags, NULL);
  }
}

gboolean
bacon_video_widget_get_deinterlacing (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);

  return bvw->priv->deinterlace;
}

gboolean
bacon_video_widget_set_tv_out (BaconVideoWidget *bvw, TvOutType tvout)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);

  bvw->priv->tv_out_type = tvout;
  if (bvw->priv->gc != NULL) {
    gconf_client_set_int (bvw->priv->gc,
                          GCONF_PREFIX "/tv_out_type", tvout, NULL);
  }

#ifdef HAVE_NVTV
  if (tvout == TV_OUT_NVTV_PAL) {
    nvtv_simple_set_tvsystem (NVTV_SIMPLE_TVSYSTEM_PAL);
  } else if (tvout == TV_OUT_NVTV_NTSC) {
    nvtv_simple_set_tvsystem (NVTV_SIMPLE_TVSYSTEM_NTSC);
  }
#endif

  return FALSE;
}

TvOutType
bacon_video_widget_get_tv_out (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, TV_OUT_NONE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), TV_OUT_NONE);

  return bvw->priv->tv_out_type;
}

BaconVideoWidgetAudioOutType
bacon_video_widget_get_audio_out_type (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, BVW_AUDIO_SOUND_STEREO);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), BVW_AUDIO_SOUND_STEREO);

  return bvw->priv->speakersetup;
}

gboolean
bacon_video_widget_set_audio_out_type (BaconVideoWidget *bvw,
                                       BaconVideoWidgetAudioOutType type)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);

  if (type == bvw->priv->speakersetup)
    return FALSE;

  bvw->priv->speakersetup = type;
  if (bvw->priv->gc != NULL) {
    gconf_client_set_int (bvw->priv->gc,
                          GCONF_PREFIX "/audio_output_type", type, NULL);
  }

  return FALSE;
}

/* =========================================== */
/*                                             */
/*               Play/Pause, Stop              */
/*                                             */
/* =========================================== */

gboolean
bacon_video_widget_open_with_subtitle (BaconVideoWidget *bvw,
                                       const gchar *mrl,
                                       const gchar *subtitle_uri,
                                       GError **error)
{
  GstStateChangeReturn ret;
  gchar *uri = NULL;
  gchar *suburi = NULL;

  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (mrl != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (bvw->priv->play != NULL, FALSE);
  g_return_val_if_fail (bvw->priv->mrl == NULL, FALSE);

  bvw_stop_timer (bvw);
  gst_element_set_state (bvw->priv->play, GST_STATE_READY);

  bvw->priv->mrl = g_strdup (mrl);
  g_clear_pointer (&bvw->priv->last_error_message, g_free);
  bvw->priv->got_redirect = FALSE;
  bvw_reset_media_state (bvw);

  if (g_strrstr (bvw->priv->mrl, "#subtitle:") != NULL) {
    gchar **uris = g_strsplit (bvw->priv->mrl, "#subtitle:", 2);
    uri = bvw_mrl_to_uri (uris[0]);
    suburi = bvw_mrl_to_uri (uris[1]);
    g_strfreev (uris);
  } else {
    uri = bvw_mrl_to_uri (bvw->priv->mrl);
    if (subtitle_uri != NULL)
      suburi = bvw_mrl_to_uri (subtitle_uri);
  }

  g_object_set (G_OBJECT (bvw->priv->play),
                "uri", uri,
                "suburi", suburi,
                NULL);
  g_free (uri);
  g_free (suburi);

  ret = gst_element_set_state (bvw->priv->play, GST_STATE_PAUSED);
  if (ret == GST_STATE_CHANGE_ASYNC &&
      (bvw->priv->use_type == BVW_USE_TYPE_CAPTURE ||
       bvw->priv->use_type == BVW_USE_TYPE_METADATA)) {
    ret = gst_element_get_state (bvw->priv->play, NULL, NULL, 5 * GST_SECOND);
  }

  if (ret == GST_STATE_CHANGE_FAILURE && !bvw->priv->got_redirect) {
    GstMessage *err_msg = NULL;
    GError *gst_err = NULL;

    if (bvw->priv->bus != NULL) {
      err_msg = gst_bus_pop_filtered (bvw->priv->bus, GST_MESSAGE_ERROR);
      if (err_msg != NULL) {
        gst_message_parse_error (err_msg, &gst_err, NULL);
        gst_message_unref (err_msg);
      }
    }

    if (gst_err != NULL) {
      g_set_error (error, BVW_ERROR, bvw_error_code_from_gst (gst_err),
                   "%s", gst_err->message ? gst_err->message : _("Failed to open media"));
      g_error_free (gst_err);
    } else {
      g_set_error (error, BVW_ERROR, BVW_ERROR_GENERIC, "%s",
                   bvw->priv->last_error_message
                   ? bvw->priv->last_error_message
                   : _("Failed to open; reason unknown"));
    }

    gst_element_set_state (bvw->priv->play, GST_STATE_READY);
    g_clear_pointer (&bvw->priv->mrl, g_free);
    return FALSE;
  }

  if (ret == GST_STATE_CHANGE_SUCCESS || ret == GST_STATE_CHANGE_NO_PREROLL) {
    bvw_update_stream_info (bvw);
  }

  g_signal_emit (bvw, bvw_table_signals[SIGNAL_CHANNELS_CHANGE], 0);

  return TRUE;
}

gboolean
bacon_video_widget_play (BaconVideoWidget *bvw, GError **error)
{
  GstStateChangeReturn ret;

  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  g_clear_pointer (&bvw->priv->last_error_message, g_free);

  ret = gst_element_set_state (bvw->priv->play, GST_STATE_PLAYING);
  if (ret == GST_STATE_CHANGE_FAILURE) {
    g_set_error (error, BVW_ERROR, BVW_ERROR_GENERIC, "%s",
                 bvw->priv->last_error_message
                 ? bvw->priv->last_error_message
                 : _("Failed to play; reason unknown"));
    return FALSE;
  }

  return TRUE;
}

gboolean
bacon_video_widget_seek (BaconVideoWidget *bvw, float position, GError **gerror)
{
  gint64 seek_time;

  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  g_clear_pointer (&bvw->priv->last_error_message, g_free);

  seek_time = (gint64) ((gdouble) bvw->priv->stream_length *
                        (gdouble) GST_MSECOND *
                        (gdouble) CLAMP (position, 0.0f, 1.0f));

  return gst_element_seek_simple (bvw->priv->play,
                                  GST_FORMAT_TIME,
                                  GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
                                  seek_time);
}

gboolean
bacon_video_widget_seek_time (BaconVideoWidget *bvw, gint64 time_ms, GError **gerror)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  g_clear_pointer (&bvw->priv->last_error_message, g_free);

  if (time_ms < 0)
    time_ms = 0;

  return gst_element_seek_simple (bvw->priv->play,
                                  GST_FORMAT_TIME,
                                  GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
                                  time_ms * GST_MSECOND);
}

void
bacon_video_widget_stop (BaconVideoWidget *bvw)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  bvw_stop_timer (bvw);
  gst_element_set_state (bvw->priv->play, GST_STATE_READY);
}

void
bacon_video_widget_close (BaconVideoWidget *bvw)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  bvw_stop_timer (bvw);
  gst_element_set_state (bvw->priv->play, GST_STATE_READY);
  bvw_reset_media_state (bvw);
  g_clear_pointer (&bvw->priv->mrl, g_free);

  g_signal_emit (bvw, bvw_table_signals[SIGNAL_CHANNELS_CHANGE], 0);
}

void
bacon_video_widget_dvd_event (BaconVideoWidget *bvw,
                              BaconVideoWidgetDVDEvent type)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  switch (type) {
    case BVW_DVD_ROOT_MENU:
    case BVW_DVD_TITLE_MENU:
    case BVW_DVD_SUBPICTURE_MENU:
    case BVW_DVD_AUDIO_MENU:
    case BVW_DVD_ANGLE_MENU:
    case BVW_DVD_CHAPTER_MENU: {
      GstNavigation *nav = bvw_get_navigation (bvw);
      if (nav != NULL) {
        GstNavigationCommand cmd = GST_NAVIGATION_COMMAND_DVD_MENU;
        switch (type) {
          case BVW_DVD_ROOT_MENU:
            cmd = GST_NAVIGATION_COMMAND_DVD_ROOT_MENU;
            break;
          case BVW_DVD_TITLE_MENU:
            cmd = GST_NAVIGATION_COMMAND_DVD_TITLE_MENU;
            break;
          case BVW_DVD_SUBPICTURE_MENU:
            cmd = GST_NAVIGATION_COMMAND_DVD_SUBPICTURE_MENU;
            break;
          case BVW_DVD_AUDIO_MENU:
            cmd = GST_NAVIGATION_COMMAND_DVD_AUDIO_MENU;
            break;
          case BVW_DVD_ANGLE_MENU:
            cmd = GST_NAVIGATION_COMMAND_DVD_ANGLE_MENU;
            break;
          case BVW_DVD_CHAPTER_MENU:
            cmd = GST_NAVIGATION_COMMAND_DVD_CHAPTER_MENU;
            break;
          default:
            break;
        }
        gst_navigation_send_command (nav, cmd);
        g_object_unref (nav);
      }
      break;
    }

    case BVW_DVD_NEXT_CHAPTER:
    case BVW_DVD_PREV_CHAPTER:
    case BVW_DVD_NEXT_TITLE:
    case BVW_DVD_PREV_TITLE:
    case BVW_DVD_NEXT_ANGLE:
    case BVW_DVD_PREV_ANGLE: {
      GstFormat fmt;
      gint64 val = 0;
      gint dir;

      if (type == BVW_DVD_NEXT_CHAPTER ||
          type == BVW_DVD_NEXT_TITLE ||
          type == BVW_DVD_NEXT_ANGLE)
        dir = 1;
      else
        dir = -1;

      if (type == BVW_DVD_NEXT_CHAPTER || type == BVW_DVD_PREV_CHAPTER)
        fmt = gst_format_get_by_nick ("chapter");
      else if (type == BVW_DVD_NEXT_TITLE || type == BVW_DVD_PREV_TITLE)
        fmt = gst_format_get_by_nick ("title");
      else
        fmt = gst_format_get_by_nick ("angle");

      if (fmt != GST_FORMAT_UNDEFINED &&
          gst_element_query_position (bvw->priv->play, fmt, &val)) {
        val += dir;
        if (val >= 0) {
          gst_element_seek_simple (bvw->priv->play, fmt,
                                   GST_SEEK_FLAG_FLUSH, val);
        }
      }
      break;
    }

    default:
      break;
  }
}

void
bacon_video_widget_set_logo (BaconVideoWidget *bvw, gchar *filename)
{
  GError *error = NULL;

  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  g_clear_object (&bvw->priv->logo_pixbuf);

  if (filename == NULL)
    return;

  bvw->priv->logo_pixbuf = gdk_pixbuf_new_from_file (filename, &error);

  if (error != NULL) {
    g_warning ("An error occurred trying to open logo %s: %s",
               filename, error->message);
    g_error_free (error);
  } else {
    gint w, h;

    shrink_toplevel (bvw);
    get_media_size (bvw, &w, &h);
    totem_widget_set_preferred_size (GTK_WIDGET (bvw), w, h);
  }
}

void
bacon_video_widget_set_logo_mode (BaconVideoWidget *bvw, gboolean logo_mode)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  if (bvw->priv->logo_mode != logo_mode) {
    bvw->priv->logo_mode = logo_mode;
    if (GTK_WIDGET_REALIZED (GTK_WIDGET (bvw)))
      gtk_widget_queue_draw (GTK_WIDGET (bvw));
  }
}

gboolean
bacon_video_widget_get_logo_mode (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);

  return bvw->priv->logo_mode;
}

void
bacon_video_widget_pause (BaconVideoWidget *bvw)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  gst_element_set_state (bvw->priv->play, GST_STATE_PAUSED);
}

void
bacon_video_widget_set_proprietary_plugins_path (BaconVideoWidget *bvw,
                                                 const char *path)
{
}

gboolean
bacon_video_widget_can_set_volume (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  return TRUE;
}

void
bacon_video_widget_set_volume (BaconVideoWidget *bvw, int volume)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  volume = CLAMP (volume, 0, 100);
  if (GST_IS_STREAM_VOLUME (bvw->priv->play)) {
    gst_stream_volume_set_volume (GST_STREAM_VOLUME (bvw->priv->play),
                                  GST_STREAM_VOLUME_FORMAT_CUBIC,
                                  (gdouble) volume / 100.0);
  } else {
    g_object_set (G_OBJECT (bvw->priv->play), "volume",
                  (gdouble) volume / 100.0, NULL);
  }
}

int
bacon_video_widget_get_volume (BaconVideoWidget *bvw)
{
  gdouble vol = 0.0;

  g_return_val_if_fail (bvw != NULL, -1);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), -1);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), -1);

  if (GST_IS_STREAM_VOLUME (bvw->priv->play)) {
    vol = gst_stream_volume_get_volume (GST_STREAM_VOLUME (bvw->priv->play),
                                        GST_STREAM_VOLUME_FORMAT_CUBIC);
  } else {
    g_object_get (G_OBJECT (bvw->priv->play), "volume", &vol, NULL);
  }

  return CLAMP ((gint) (vol * 100.0 + 0.5), 0, 100);
}

gboolean
bacon_video_widget_fullscreen_mode_available (BaconVideoWidget *bvw,
                                              TvOutType tvout)
{
  switch (tvout) {
    case TV_OUT_NONE:
      return TRUE;
    case TV_OUT_NVTV_NTSC:
    case TV_OUT_NVTV_PAL:
#ifdef HAVE_NVTV
      if (!(nvtv_simple_init () && nvtv_enable_autoresize (TRUE))) {
        nvtv_simple_enable (FALSE);
      }
      return nvtv_simple_is_available ();
#else
      return FALSE;
#endif
    case TV_OUT_DXR3:
      return FALSE;
  }

  return FALSE;
}

void
bacon_video_widget_set_fullscreen (BaconVideoWidget *bvw,
                                   gboolean fullscreen)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  bvw->priv->fullscreen_mode = fullscreen;

#ifdef HAVE_NVTV
  if (bvw->priv->tv_out_type != TV_OUT_NVTV_NTSC &&
      bvw->priv->tv_out_type != TV_OUT_NVTV_PAL)
    return;

  if (!fullscreen) {
    if (nvtv_simple_get_state () == NVTV_SIMPLE_TV_ON)
      nvtv_simple_switch (NVTV_SIMPLE_TV_OFF, 0, 0);
  } else {
    nvtv_simple_switch (NVTV_SIMPLE_TV_ON,
                        bvw->priv->video_width,
                        bvw->priv->video_height);
  }
#endif
}

void
bacon_video_widget_set_show_cursor (BaconVideoWidget *bvw,
                                    gboolean show_cursor)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  if (bvw->priv->video_window != NULL) {
    if (!show_cursor)
      eel_gdk_window_set_invisible_cursor (bvw->priv->video_window);
    else
      gdk_window_set_cursor (bvw->priv->video_window, NULL);
  }

  bvw->priv->cursor_shown = show_cursor;
}

gboolean
bacon_video_widget_get_show_cursor (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);

  return bvw->priv->cursor_shown;
}

void
bacon_video_widget_set_media_device (BaconVideoWidget *bvw, const char *path)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  g_free (bvw->priv->media_device);
  bvw->priv->media_device = g_strdup (path);
}

void
bacon_video_widget_set_video_device (BaconVideoWidget *bvw, const char *path)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  g_free (bvw->priv->video_device);
  bvw->priv->video_device = g_strdup (path);
}

gboolean
bacon_video_widget_set_show_visuals (BaconVideoWidget *bvw,
                                     gboolean show_visuals)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  bvw->priv->show_vfx = show_visuals;
  if (bvw->priv->gc != NULL) {
    gconf_client_set_bool (bvw->priv->gc,
                           GCONF_PREFIX "/enable_visualization",
                           show_visuals, NULL);
  }

  bvw_setup_vis (bvw);

  return TRUE;
}

static gboolean
filter_vis_features (GstPluginFeature *feature, gpointer data)
{
  GstElementFactory *factory;
  const gchar *klass;

  if (!GST_IS_ELEMENT_FACTORY (feature))
    return FALSE;

  factory = GST_ELEMENT_FACTORY (feature);
  klass = gst_element_factory_get_metadata (factory, GST_ELEMENT_METADATA_KLASS);
  if (klass == NULL || strstr (klass, "Visualization") == NULL)
    return FALSE;

  return TRUE;
}

GList *
bacon_video_widget_get_visuals_list (BaconVideoWidget *bvw)
{
  GList *features, *l;
  GList *vis_plugins_list = NULL;

  g_return_val_if_fail (bvw != NULL, NULL);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), NULL);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), NULL);

  if (bvw->priv->vis_plugins_list != NULL)
    return bvw->priv->vis_plugins_list;

  features = gst_registry_feature_filter (gst_registry_get (),
                                          filter_vis_features,
                                          FALSE, NULL);
  for (l = features; l != NULL; l = l->next) {
    GstPluginFeature *feature = GST_PLUGIN_FEATURE (l->data);
    vis_plugins_list = g_list_prepend (vis_plugins_list,
                                       g_strdup (gst_plugin_feature_get_name (feature)));
  }
  gst_plugin_feature_list_free (features);

  bvw->priv->vis_plugins_list = g_list_reverse (vis_plugins_list);

  return bvw->priv->vis_plugins_list;
}

gboolean
bacon_video_widget_set_visuals (BaconVideoWidget *bvw, const char *name)
{
  GstElementFactory *factory;

  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  if (name == NULL)
    return FALSE;

  factory = gst_element_factory_find (name);
  if (factory == NULL)
    return FALSE;
  gst_object_unref (factory);

  g_free (bvw->priv->vis_element_name);
  bvw->priv->vis_element_name = g_strdup (name);

  if (bvw->priv->gc != NULL) {
    gconf_client_set_string (bvw->priv->gc,
                             GCONF_PREFIX "/visualization_element",
                             name, NULL);
  }

  bvw_setup_vis (bvw);

  return TRUE;
}

void
bacon_video_widget_set_visuals_quality (BaconVideoWidget *bvw,
                                        VisualsQuality quality)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  if (bvw->priv->visq == quality)
    return;

  bvw->priv->visq = quality;
  if (bvw->priv->gc != NULL) {
    gconf_client_set_int (bvw->priv->gc,
                          GCONF_PREFIX "/visualization_quality",
                          quality, NULL);
  }
}

gboolean
bacon_video_widget_get_auto_resize (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);

  return bvw->priv->auto_resize;
}

void
bacon_video_widget_set_auto_resize (BaconVideoWidget *bvw,
                                    gboolean auto_resize)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  bvw->priv->auto_resize = auto_resize;
}

void
bacon_video_widget_set_aspect_ratio (BaconVideoWidget *bvw,
                                     BaconVideoWidgetAspectRatio ratio)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));

  bvw->priv->ratio_type = ratio;
  if (GTK_WIDGET_REALIZED (GTK_WIDGET (bvw)))
    gtk_widget_queue_resize (GTK_WIDGET (bvw));
}

BaconVideoWidgetAspectRatio
bacon_video_widget_get_aspect_ratio (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, BVW_RATIO_AUTO);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), BVW_RATIO_AUTO);

  return bvw->priv->ratio_type;
}

void
bacon_video_widget_set_scale_ratio (BaconVideoWidget *bvw, gfloat ratio)
{
  gint w, h;

  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  get_media_size (bvw, &w, &h);
  if (ratio == 0.0f) {
    if (totem_ratio_fits_screen (bvw->priv->video_window, w, h, 2.0f))
      ratio = 2.0f;
    else if (totem_ratio_fits_screen (bvw->priv->video_window, w, h, 1.0f))
      ratio = 1.0f;
    else if (totem_ratio_fits_screen (bvw->priv->video_window, w, h, 0.5f))
      ratio = 0.5f;
    else
      return;
  } else {
    if (!totem_ratio_fits_screen (bvw->priv->video_window, w, h, ratio))
      return;
  }

  w = MAX (1, (gint) ((gfloat) w * ratio));
  h = MAX (1, (gint) ((gfloat) h * ratio));
  shrink_toplevel (bvw);
  totem_widget_set_preferred_size (GTK_WIDGET (bvw), w, h);
}

gboolean
bacon_video_widget_can_set_zoom (BaconVideoWidget *bvw)
{
  return FALSE;
}

void
bacon_video_widget_set_zoom (BaconVideoWidget *bvw, int zoom)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
}

int
bacon_video_widget_get_zoom (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, 100);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), 100);

  return 100;
}

int
bacon_video_widget_get_video_property (BaconVideoWidget *bvw,
                                       BaconVideoWidgetVideoProperty type)
{
  int value = 65535 / 2;

  g_return_val_if_fail (bvw != NULL, value);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), value);
  g_return_val_if_fail ((guint) type < G_N_ELEMENTS (video_props_str), value);

  if (bvw->priv->play != NULL && GST_IS_COLOR_BALANCE (bvw->priv->play)) {
    GstColorBalance *balance = GST_COLOR_BALANCE (bvw->priv->play);
    GstColorBalanceChannel *channel = bvw_find_color_balance_channel (balance, type);

    if (channel != NULL) {
      if (channel->max_value > channel->min_value) {
        int raw = gst_color_balance_get_value (balance, channel);
        value = (int) (((gdouble) raw - channel->min_value) * 65535.0 /
                       ((gdouble) channel->max_value - channel->min_value));
        value = CLAMP (value, 0, 65535);
      }
      g_object_unref (channel);
      return value;
    }
  }

  if (bvw->priv->gc != NULL) {
    GConfValue *confvalue = gconf_client_get_without_default (bvw->priv->gc,
                                                              video_props_str[type],
                                                              NULL);
    if (confvalue != NULL) {
      if (confvalue->type == GCONF_VALUE_INT)
        value = gconf_value_get_int (confvalue);
      gconf_value_free (confvalue);
    }
  }

  return value;
}

void
bacon_video_widget_set_video_property (BaconVideoWidget *bvw,
                                       BaconVideoWidgetVideoProperty type,
                                       int value)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail ((guint) type < G_N_ELEMENTS (video_props_str));

  if (value < 0 || value > 65535)
    return;

  bvw_apply_video_property (bvw, type, value);

  if (bvw->priv->gc != NULL) {
    gconf_client_set_int (bvw->priv->gc, video_props_str[type], value, NULL);
  }
}

float
bacon_video_widget_get_position (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, -1.0f);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), -1.0f);

  return bvw->priv->current_position;
}

gint64
bacon_video_widget_get_current_time (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, -1);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), -1);

  return bvw->priv->current_time;
}

gint64
bacon_video_widget_get_stream_length (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, -1);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), -1);

  if (bvw->priv->stream_length == 0 && bvw->priv->play != NULL)
    bvw_update_duration_and_seekable (bvw);

  return bvw->priv->stream_length;
}

gboolean
bacon_video_widget_is_playing (BaconVideoWidget *bvw)
{
  GstState state = GST_STATE_NULL;

  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  gst_element_get_state (bvw->priv->play, &state, NULL, 0);

  return (state == GST_STATE_PLAYING);
}

gboolean
bacon_video_widget_is_seekable (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  return bvw->priv->seekable;
}

gboolean
bacon_video_widget_can_play (BaconVideoWidget *bvw, MediaType type)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  switch (type) {
    case MEDIA_TYPE_CDDA:
    case MEDIA_TYPE_VCD:
    case MEDIA_TYPE_DVD:
      return TRUE;
    default:
      return FALSE;
  }
}

const gchar **
bacon_video_widget_get_mrls (BaconVideoWidget *bvw, MediaType type)
{
  g_return_val_if_fail (bvw != NULL, NULL);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), NULL);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), NULL);

  switch (type) {
    case MEDIA_TYPE_CDDA: {
      static const gchar *uri[] = { "cdda://", NULL };
      return uri;
    }
    case MEDIA_TYPE_VCD: {
      static const gchar *uri[] = { "vcd://", NULL };
      return uri;
    }
    case MEDIA_TYPE_DVD: {
      static const gchar *uri[] = { "dvd://", NULL };
      return uri;
    }
    default:
      return NULL;
  }
}

/* ============================================================= */
/*                                                               */
/*                          Metadata                             */
/*                                                               */
/* ============================================================= */

static void
bacon_video_widget_get_metadata_string (BaconVideoWidget *bvw,
                                        BaconVideoWidgetMetadataType type,
                                        GValue *value)
{
  char *string = NULL;
  gboolean res = FALSE;

  g_value_init (value, G_TYPE_STRING);

  if (bvw->priv->play == NULL || bvw->priv->tagcache == NULL) {
    g_value_set_string (value, NULL);
    return;
  }

  switch (type) {
    case BVW_INFO_TITLE:
      res = gst_tag_list_get_string (bvw->priv->tagcache,
                                     GST_TAG_TITLE, &string);
      break;
    case BVW_INFO_ARTIST:
      res = gst_tag_list_get_string (bvw->priv->tagcache,
                                     GST_TAG_ARTIST, &string);
      break;
    case BVW_INFO_YEAR: {
      GstDateTime *dt = NULL;
      GDate *date = NULL;

      if (gst_tag_list_get_date_time (bvw->priv->tagcache,
                                      GST_TAG_DATE_TIME, &dt)) {
        if (gst_date_time_has_year (dt)) {
          string = g_strdup_printf ("%d", gst_date_time_get_year (dt));
          res = TRUE;
        }
        gst_date_time_unref (dt);
      } else if (gst_tag_list_get_date (bvw->priv->tagcache,
                                        GST_TAG_DATE, &date)) {
        if (g_date_valid (date)) {
          string = g_strdup_printf ("%u", (guint) g_date_get_year (date));
          res = TRUE;
        }
        g_date_free (date);
      }
      break;
    }
    case BVW_INFO_ALBUM:
      res = gst_tag_list_get_string (bvw->priv->tagcache,
                                     GST_TAG_ALBUM, &string);
      break;
    case BVW_INFO_VIDEO_CODEC:
      res = gst_tag_list_get_string (bvw->priv->tagcache,
                                     GST_TAG_VIDEO_CODEC, &string);
      break;
    case BVW_INFO_AUDIO_CODEC:
      res = gst_tag_list_get_string (bvw->priv->tagcache,
                                     GST_TAG_AUDIO_CODEC, &string);
      break;
    case BVW_INFO_CDINDEX:
      res = gst_tag_list_get_string (bvw->priv->tagcache,
                                     GST_TAG_CDDA_MUSICBRAINZ_DISCID, &string);
      break;
    default:
      g_assert_not_reached ();
  }

  if (res)
    g_value_take_string (value, string);
  else
    g_value_set_string (value, NULL);
}

static void
bacon_video_widget_get_metadata_int (BaconVideoWidget *bvw,
                                     BaconVideoWidgetMetadataType type,
                                     GValue *value)
{
  int integer = 0;

  g_value_init (value, G_TYPE_INT);

  if (bvw->priv->play == NULL) {
    g_value_set_int (value, 0);
    return;
  }

  switch (type) {
    case BVW_INFO_DURATION:
      integer = (int) (bacon_video_widget_get_stream_length (bvw) / 1000);
      break;
    case BVW_INFO_DIMENSION_X:
      integer = bvw->priv->video_width;
      break;
    case BVW_INFO_DIMENSION_Y:
      integer = bvw->priv->video_height;
      break;
    case BVW_INFO_FPS:
      integer = (int) (bvw->priv->video_fps + 0.5);
      break;
    case BVW_INFO_BITRATE: {
      guint num, t = 0;

      integer = 0;
      if (bvw->priv->tagcache == NULL)
        break;
      for (num = 0; ; num++) {
        if (!gst_tag_list_get_uint_index (bvw->priv->tagcache,
                                          GST_TAG_BITRATE, num, &t))
          break;
        integer += (int) (t / 1000);
      }
      break;
    }
    default:
      g_assert_not_reached ();
  }

  g_value_set_int (value, integer);
}

static void
bacon_video_widget_get_metadata_bool (BaconVideoWidget *bvw,
                                      BaconVideoWidgetMetadataType type,
                                      GValue *value)
{
  gboolean boolean = FALSE;

  g_value_init (value, G_TYPE_BOOLEAN);

  if (bvw->priv->play == NULL) {
    g_value_set_boolean (value, FALSE);
    return;
  }

  switch (type) {
    case BVW_INFO_HAS_VIDEO:
      boolean = bvw->priv->media_has_video;
      break;
    case BVW_INFO_HAS_AUDIO:
      boolean = bvw->priv->media_has_audio;
      break;
    default:
      g_assert_not_reached ();
  }

  g_value_set_boolean (value, boolean);
}

void
bacon_video_widget_get_metadata (BaconVideoWidget *bvw,
                                 BaconVideoWidgetMetadataType type,
                                 GValue *value)
{
  g_return_if_fail (bvw != NULL);
  g_return_if_fail (BACON_IS_VIDEO_WIDGET (bvw));
  g_return_if_fail (GST_IS_ELEMENT (bvw->priv->play));

  switch (type) {
    case BVW_INFO_TITLE:
    case BVW_INFO_ARTIST:
    case BVW_INFO_YEAR:
    case BVW_INFO_ALBUM:
    case BVW_INFO_VIDEO_CODEC:
    case BVW_INFO_AUDIO_CODEC:
    case BVW_INFO_CDINDEX:
      bacon_video_widget_get_metadata_string (bvw, type, value);
      break;
    case BVW_INFO_DURATION:
    case BVW_INFO_DIMENSION_X:
    case BVW_INFO_DIMENSION_Y:
    case BVW_INFO_FPS:
    case BVW_INFO_BITRATE:
      bacon_video_widget_get_metadata_int (bvw, type, value);
      break;
    case BVW_INFO_HAS_VIDEO:
    case BVW_INFO_HAS_AUDIO:
      bacon_video_widget_get_metadata_bool (bvw, type, value);
      break;
    default:
      g_assert_not_reached ();
  }
}

/* ============================================================= */
/*                                                               */
/*                     Screenshot Functions                      */
/*                                                               */
/* ============================================================= */

gboolean
bacon_video_widget_can_get_frames (BaconVideoWidget *bvw, GError **error)
{
  g_return_val_if_fail (bvw != NULL, FALSE);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), FALSE);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), FALSE);

  if (!bvw->priv->media_has_video)
    bvw_update_stream_info (bvw);

  if (!bvw->priv->media_has_video) {
    g_set_error (error, BVW_ERROR, BVW_ERROR_AUDIO_ONLY,
                 "%s", _("Media contains no supported video streams"));
    return FALSE;
  }

  return TRUE;
}

GdkPixbuf *
bacon_video_widget_get_current_frame (BaconVideoWidget *bvw)
{
  g_return_val_if_fail (bvw != NULL, NULL);
  g_return_val_if_fail (BACON_IS_VIDEO_WIDGET (bvw), NULL);
  g_return_val_if_fail (GST_IS_ELEMENT (bvw->priv->play), NULL);

  return bvw_frame_conv_get_pixbuf (bvw->priv->play);
}

/* ============================================================= */
/*                                                               */
/*                   Initialization & Creation                   */
/*                                                               */
/* ============================================================= */

struct poptOption *
bacon_video_widget_get_popt_table (void)
{
  static struct poptOption options[] = {
    { NULL, '\0', 0, NULL, 0, NULL, NULL }
  };

  return options;
}

void
bacon_video_widget_init_backend (int *argc, char ***argv)
{
  gst_init (argc, argv);
}

GQuark
bacon_video_widget_error_quark (void)
{
  return g_quark_from_static_string ("bvw-error-quark");
}

static gboolean
bvw_gconf_get_int (GConfClient *gc, const char *key, gint *out_val)
{
  GConfValue *val;

  if (gc == NULL)
    return FALSE;

  val = gconf_client_get_without_default (gc, key, NULL);
  if (val == NULL)
    return FALSE;

  if (val->type == GCONF_VALUE_INT) {
    *out_val = gconf_value_get_int (val);
    gconf_value_free (val);
    return TRUE;
  }

  gconf_value_free (val);
  return FALSE;
}

static gboolean
bvw_gconf_get_bool (GConfClient *gc, const char *key, gboolean *out_val)
{
  GConfValue *val;

  if (gc == NULL)
    return FALSE;

  val = gconf_client_get_without_default (gc, key, NULL);
  if (val == NULL)
    return FALSE;

  if (val->type == GCONF_VALUE_BOOL) {
    *out_val = gconf_value_get_bool (val);
    gconf_value_free (val);
    return TRUE;
  }

  gconf_value_free (val);
  return FALSE;
}

static char *
bvw_gconf_get_string (GConfClient *gc, const char *key)
{
  GConfValue *val;
  char *ret = NULL;

  if (gc == NULL)
    return NULL;

  val = gconf_client_get_without_default (gc, key, NULL);
  if (val == NULL)
    return NULL;

  if (val->type == GCONF_VALUE_STRING)
    ret = g_strdup (gconf_value_get_string (val));

  gconf_value_free (val);
  return ret;
}

GtkWidget *
bacon_video_widget_new (int width, int height,
                        BvwUseType type, GError **err)
{
  BaconVideoWidget *bvw;
  GstElement *audio_sink = NULL, *video_sink = NULL;
  gint flags = 0;
  gint i, ival;
  gboolean bval;

  if (!gst_is_initialized ())
    gst_init (NULL, NULL);

  bvw = BACON_VIDEO_WIDGET (g_object_new (bacon_video_widget_get_type (), NULL));
  bvw->priv->use_type = type;

  if (width > 0)
    bvw->priv->init_width = (guint) width;
  if (height > 0)
    bvw->priv->init_height = (guint) height;

  bvw->priv->play = gst_element_factory_make ("playbin", "play");
  if (bvw->priv->play == NULL) {
    g_set_error (err, BVW_ERROR, BVW_ERROR_PLUGIN_LOAD,
                 "%s", _("Failed to create a GStreamer play object"));
    g_object_ref_sink (bvw);
    g_object_unref (bvw);
    return NULL;
  }
  gst_object_ref_sink (bvw->priv->play);

  bvw->priv->speakersetup = BVW_AUDIO_SOUND_STEREO;
  bvw->priv->media_device = g_strdup ("/dev/dvd");
  bvw->priv->visq = VISUAL_SMALL;
  bvw->priv->show_vfx = FALSE;
  bvw->priv->tv_out_type = TV_OUT_NONE;
  bvw->priv->connection_speed = 0;
  bvw->priv->cursor_shown = TRUE;
  bvw->priv->logo_mode = TRUE;
  bvw->priv->auto_resize = TRUE;

  /* Configure sinks according to use type */
  switch (type) {
    case BVW_USE_TYPE_VIDEO:
      video_sink = gst_element_factory_make ("autovideosink", "video-sink");
      audio_sink = gst_element_factory_make ("autoaudiosink", "audio-sink");
      break;
    case BVW_USE_TYPE_AUDIO:
      audio_sink = gst_element_factory_make ("autoaudiosink", "audio-sink");
      video_sink = gst_element_factory_make ("fakesink", "fakevideosink");
      break;
    case BVW_USE_TYPE_CAPTURE:
      video_sink = gst_element_factory_make ("fakesink", "fakevideosink");
      if (video_sink != NULL) {
        g_object_set (video_sink,
                      "enable-last-sample", TRUE,
                      "sync", TRUE,
                      NULL);
      }
      audio_sink = gst_element_factory_make ("fakesink", "fakeaudiosink");
      break;
    case BVW_USE_TYPE_METADATA:
    default:
      video_sink = gst_element_factory_make ("fakesink", "fakevideosink");
      audio_sink = gst_element_factory_make ("fakesink", "fakeaudiosink");
      break;
  }

  if (video_sink == NULL)
    video_sink = gst_element_factory_make ("fakesink", "fakevideosink");
  if (audio_sink == NULL)
    audio_sink = gst_element_factory_make ("fakesink", "fakeaudiosink");

  if (video_sink == NULL || audio_sink == NULL) {
    g_set_error (err, BVW_ERROR, BVW_ERROR_PLUGIN_LOAD,
                 "%s", _("Failed to create GStreamer output sinks"));
    if (video_sink != NULL) {
      gst_object_ref_sink (video_sink);
      gst_object_unref (video_sink);
    }
    if (audio_sink != NULL) {
      gst_object_ref_sink (audio_sink);
      gst_object_unref (audio_sink);
    }
    g_object_ref_sink (bvw);
    g_object_unref (bvw);
    return NULL;
  }

  gst_object_ref_sink (video_sink);
  g_object_set (G_OBJECT (bvw->priv->play), "video-sink", video_sink, NULL);
  gst_object_unref (video_sink);

  gst_object_ref_sink (audio_sink);
  g_object_set (G_OBJECT (bvw->priv->play), "audio-sink", audio_sink, NULL);
  gst_object_unref (audio_sink);

  g_object_get (G_OBJECT (bvw->priv->play), "flags", &flags, NULL);
  if (type == BVW_USE_TYPE_VIDEO) {
    flags |= GST_PLAY_FLAG_VIDEO | GST_PLAY_FLAG_AUDIO |
             GST_PLAY_FLAG_TEXT | GST_PLAY_FLAG_SOFT_VOLUME |
             GST_PLAY_FLAG_SOFT_COLORBALANCE;
  } else if (type == BVW_USE_TYPE_AUDIO) {
    flags |= GST_PLAY_FLAG_AUDIO | GST_PLAY_FLAG_SOFT_VOLUME;
    flags &= ~(GST_PLAY_FLAG_VIDEO | GST_PLAY_FLAG_TEXT | GST_PLAY_FLAG_VIS);
  } else if (type == BVW_USE_TYPE_CAPTURE) {
    flags |= GST_PLAY_FLAG_VIDEO;
    flags &= ~(GST_PLAY_FLAG_AUDIO | GST_PLAY_FLAG_TEXT | GST_PLAY_FLAG_VIS);
  } else {
    flags &= ~GST_PLAY_FLAG_VIS;
  }
  g_object_set (G_OBJECT (bvw->priv->play), "flags", flags, NULL);

  /* Attach bus watch and video overlay sync handler */
  bvw->priv->bus = gst_element_get_bus (bvw->priv->play);
  bvw->priv->bus_watch_id = gst_bus_add_watch (bvw->priv->bus,
                                               bvw_bus_message_cb, bvw);
  if (type == BVW_USE_TYPE_VIDEO) {
    gst_bus_set_sync_handler (bvw->priv->bus, bvw_bus_sync_handler, bvw, NULL);
  }

  g_signal_connect (G_OBJECT (bvw->priv->play), "notify::source",
                    G_CALLBACK (got_source), bvw);

  /* Read saved GConf settings when interactive */
  if (type == BVW_USE_TYPE_VIDEO || type == BVW_USE_TYPE_AUDIO) {
    bvw->priv->gc = gconf_client_get_default ();

    for (i = 0; i < 4; i++) {
      if (bvw_gconf_get_int (bvw->priv->gc, video_props_str[i], &ival))
        bvw_apply_video_property (bvw, (BaconVideoWidgetVideoProperty) i, ival);
    }

    if (bvw_gconf_get_int (bvw->priv->gc, GCONF_PREFIX "/audio_output_type", &ival))
      bvw->priv->speakersetup = (BaconVideoWidgetAudioOutType) ival;

    if (bvw_gconf_get_bool (bvw->priv->gc, GCONF_PREFIX "/enable_visualization", &bval))
      bvw->priv->show_vfx = bval;

    if (bvw_gconf_get_int (bvw->priv->gc, GCONF_PREFIX "/visualization_quality", &ival))
      bvw->priv->visq = (VisualsQuality) ival;

    bvw->priv->vis_element_name =
      bvw_gconf_get_string (bvw->priv->gc, GCONF_PREFIX "/visualization_element");

    bvw_setup_vis (bvw);

    if (bvw_gconf_get_int (bvw->priv->gc, GCONF_PREFIX "/tv_out_type", &ival))
      bvw->priv->tv_out_type = (TvOutType) ival;

    if (bvw_gconf_get_int (bvw->priv->gc, GCONF_PREFIX "/connection_speed", &ival))
      bvw->priv->connection_speed = ival;
  }

  return GTK_WIDGET (bvw);
}
