/*
 *  arch-tag: Implementation of metadata reading using GStreamer 1.0 GstDiscoverer
 *
 *  Copyright (C) 2003,2004 Colin Walters <walters@verbum.org>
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
#include <libgnome/gnome-i18n.h>
#include <gst/gst.h>
#include <gst/pbutils/pbutils.h>
#include <string.h>

#include "rb-metadata.h"
#include "rb-debug.h"

static void rb_metadata_class_init (gpointer g_class, gpointer class_data);
static void rb_metadata_init (GTypeInstance *instance, gpointer g_class);
static void rb_metadata_finalize (GObject *object);

struct RBMetaDataPrivate
{
	char *uri;
	char *type;
	GHashTable *metadata;
	GstDiscoverer *discoverer;
};

static GObjectClass *parent_class = NULL;

GType
rb_metadata_get_type (void)
{
	static gsize type = 0;

	if (g_once_init_enter (&type)) {
		static const GTypeInfo our_info =
		{
			sizeof (RBMetaDataClass),
			NULL,
			NULL,
			rb_metadata_class_init,
			NULL,
			NULL,
			sizeof (RBMetaData),
			0,
			rb_metadata_init,
			NULL
		};

		GType t = g_type_register_static (G_TYPE_OBJECT,
						  "RBMetaData",
						  &our_info, 0);
		g_once_init_leave (&type, t);
	}

	return (GType) type;
}

static void
rb_metadata_class_init (gpointer g_class, gpointer class_data)
{
	RBMetaDataClass *klass = g_class;
	GObjectClass *object_class = G_OBJECT_CLASS (klass);

	parent_class = g_type_class_peek_parent (klass);
	object_class->finalize = rb_metadata_finalize;
}

static void
rb_metadata_init (GTypeInstance *instance, gpointer g_class)
{
	RBMetaData *md = (RBMetaData *) instance;

	md->priv = g_new0 (RBMetaDataPrivate, 1);
}

static void
rb_metadata_finalize (GObject *object)
{
	RBMetaData *md = RB_METADATA (object);

	if (md->priv->metadata != NULL)
		g_hash_table_destroy (md->priv->metadata);
	if (md->priv->discoverer != NULL)
		g_object_unref (md->priv->discoverer);
	g_free (md->priv->uri);
	g_free (md->priv->type);
	g_free (md->priv);

	G_OBJECT_CLASS (parent_class)->finalize (object);
}

RBMetaData *
rb_metadata_new (void)
{
	return RB_METADATA (g_object_new (RB_TYPE_METADATA, NULL));
}

static void
free_gvalue (GValue *val)
{
	g_value_unset (val);
	g_free (val);
}

static int
rb_metadata_gst_tag_to_field (const char *tag)
{
	if (!strcmp (tag, GST_TAG_TITLE))
		return RB_METADATA_FIELD_TITLE;
	else if (!strcmp (tag, GST_TAG_ARTIST))
		return RB_METADATA_FIELD_ARTIST;
	else if (!strcmp (tag, GST_TAG_ALBUM))
		return RB_METADATA_FIELD_ALBUM;
	else if (!strcmp (tag, GST_TAG_DATE) || !strcmp (tag, GST_TAG_DATE_TIME))
		return RB_METADATA_FIELD_DATE;
	else if (!strcmp (tag, GST_TAG_GENRE))
		return RB_METADATA_FIELD_GENRE;
	else if (!strcmp (tag, GST_TAG_COMMENT))
		return RB_METADATA_FIELD_COMMENT;
	else if (!strcmp (tag, GST_TAG_TRACK_NUMBER))
		return RB_METADATA_FIELD_TRACK_NUMBER;
	else if (!strcmp (tag, GST_TAG_TRACK_COUNT))
		return RB_METADATA_FIELD_MAX_TRACK_NUMBER;
	else if (!strcmp (tag, GST_TAG_ALBUM_VOLUME_NUMBER))
		return RB_METADATA_FIELD_DISC_NUMBER;
	else if (!strcmp (tag, GST_TAG_ALBUM_VOLUME_COUNT))
		return RB_METADATA_FIELD_MAX_DISC_NUMBER;
	else if (!strcmp (tag, GST_TAG_DESCRIPTION))
		return RB_METADATA_FIELD_DESCRIPTION;
	else if (!strcmp (tag, GST_TAG_VERSION))
		return RB_METADATA_FIELD_VERSION;
	else if (!strcmp (tag, GST_TAG_ISRC))
		return RB_METADATA_FIELD_ISRC;
	else if (!strcmp (tag, GST_TAG_ORGANIZATION))
		return RB_METADATA_FIELD_ORGANIZATION;
	else if (!strcmp (tag, GST_TAG_COPYRIGHT))
		return RB_METADATA_FIELD_COPYRIGHT;
	else if (!strcmp (tag, GST_TAG_CONTACT))
		return RB_METADATA_FIELD_CONTACT;
	else if (!strcmp (tag, GST_TAG_LICENSE))
		return RB_METADATA_FIELD_LICENSE;
	else if (!strcmp (tag, GST_TAG_PERFORMER))
		return RB_METADATA_FIELD_PERFORMER;
	else if (!strcmp (tag, GST_TAG_DURATION))
		return RB_METADATA_FIELD_DURATION;
	else if (!strcmp (tag, GST_TAG_AUDIO_CODEC) || !strcmp (tag, GST_TAG_CODEC))
		return RB_METADATA_FIELD_CODEC;
	else if (!strcmp (tag, GST_TAG_BITRATE))
		return RB_METADATA_FIELD_BITRATE;
	else if (!strcmp (tag, GST_TAG_TRACK_GAIN))
		return RB_METADATA_FIELD_TRACK_GAIN;
	else if (!strcmp (tag, GST_TAG_TRACK_PEAK))
		return RB_METADATA_FIELD_TRACK_PEAK;
	else if (!strcmp (tag, GST_TAG_ALBUM_GAIN))
		return RB_METADATA_FIELD_ALBUM_GAIN;
	else if (!strcmp (tag, GST_TAG_ALBUM_PEAK))
		return RB_METADATA_FIELD_ALBUM_PEAK;
	else
		return -1;
}

static void
rb_metadata_gst_load_tag (const GstTagList *list, const gchar *tag, gpointer user_data)
{
	RBMetaData *md = RB_METADATA (user_data);
	int tem;
	RBMetaDataField field;
	GValue *newval;
	const GValue *val;

	if (gst_tag_list_get_tag_size (list, tag) < 1)
		return;

	tem = rb_metadata_gst_tag_to_field (tag);
	if (tem < 0)
		return;
	field = (RBMetaDataField) tem;

	val = gst_tag_list_get_value_index (list, tag, 0);
	newval = g_new0 (GValue, 1);
	g_value_init (newval, rb_metadata_get_field_type (md, field));

	if (field == RB_METADATA_FIELD_DATE) {
		if (G_VALUE_HOLDS (val, G_TYPE_DATE)) {
			const GDate *date = g_value_get_boxed (val);
			if (date != NULL && g_date_valid (date)) {
				char *s = g_strdup_printf ("%04u", g_date_get_year (date));
				g_value_take_string (newval, s);
			} else {
				free_gvalue (newval);
				return;
			}
		} else if (G_VALUE_HOLDS (val, GST_TYPE_DATE_TIME)) {
			const GstDateTime *dt = g_value_get_boxed (val);
			if (dt != NULL && gst_date_time_has_year (dt)) {
				char *s = g_strdup_printf ("%04d", gst_date_time_get_year (dt));
				g_value_take_string (newval, s);
			} else {
				free_gvalue (newval);
				return;
			}
		} else if (!g_value_transform (val, newval)) {
			free_gvalue (newval);
			return;
		}
	} else if (field == RB_METADATA_FIELD_DURATION) {
		if (G_VALUE_HOLDS_UINT64 (val)) {
			guint64 duration = g_value_get_uint64 (val);
			g_value_set_long (newval, (glong) (duration / GST_SECOND));
		} else {
			free_gvalue (newval);
			return;
		}
	} else {
		if (!g_value_transform (val, newval)) {
			rb_debug ("Could not transform tag %s type %s into %s",
				  tag,
				  g_type_name (G_VALUE_TYPE (val)),
				  g_type_name (G_VALUE_TYPE (newval)));
			free_gvalue (newval);
			return;
		}
		if (field == RB_METADATA_FIELD_BITRATE) {
			gint bitrate = g_value_get_int (newval);
			g_value_set_int (newval, bitrate / 1000);
		}
	}

	g_hash_table_insert (md->priv->metadata,
			     GINT_TO_POINTER (field),
			     newval);
}

static gboolean
has_non_image_video (GstDiscovererInfo *info)
{
	GList *videos = gst_discoverer_info_get_video_streams (info);
	GList *l;
	gboolean found = FALSE;

	for (l = videos; l != NULL; l = l->next) {
		GstDiscovererVideoInfo *vinfo = GST_DISCOVERER_VIDEO_INFO (l->data);
		if (!gst_discoverer_video_info_is_image (vinfo)) {
			found = TRUE;
			break;
		}
	}

	gst_discoverer_stream_info_list_free (videos);
	return found;
}

void
rb_metadata_load (RBMetaData *md,
		  const char *uri,
		  GError **error)
{
	GstDiscovererInfo *info = NULL;
	GstDiscovererResult result;
	GError *disc_err = NULL;
	GList *audio_streams = NULL;
	GstDiscovererStreamInfo *sinfo;
	const GstTagList *tags;
	GstClockTime duration;

	g_free (md->priv->uri);
	md->priv->uri = NULL;
	g_free (md->priv->type);
	md->priv->type = NULL;

	if (md->priv->metadata != NULL) {
		g_hash_table_destroy (md->priv->metadata);
		md->priv->metadata = NULL;
	}

	if (uri == NULL)
		return;

	rb_debug ("loading metadata for uri: %s", uri);
	md->priv->uri = g_strdup (uri);
	md->priv->metadata = g_hash_table_new_full (g_direct_hash, g_direct_equal,
						    NULL, (GDestroyNotify) free_gvalue);

	if (md->priv->discoverer == NULL) {
		md->priv->discoverer = gst_discoverer_new (5 * GST_SECOND, &disc_err);
		if (md->priv->discoverer == NULL) {
			g_set_error (error,
				     RB_METADATA_ERROR,
				     RB_METADATA_ERROR_GENERAL,
				     "%s",
				     disc_err ? disc_err->message : _("Could not create GStreamer discoverer"));
			g_clear_error (&disc_err);
			return;
		}
	}

	info = gst_discoverer_discover_uri (md->priv->discoverer, uri, &disc_err);
	if (info == NULL) {
		if (disc_err != NULL) {
			g_set_error (error,
				     RB_METADATA_ERROR,
				     RB_METADATA_ERROR_GENERAL,
				     "%s",
				     disc_err->message);
			g_error_free (disc_err);
		}
		return;
	}

	result = gst_discoverer_info_get_result (info);
	if (result == GST_DISCOVERER_MISSING_PLUGINS) {
		g_set_error (error,
			     RB_METADATA_ERROR,
			     RB_METADATA_ERROR_MISSING_PLUGIN,
			     "%s",
			     _("A GStreamer plugin is missing to read this file."));
		g_clear_error (&disc_err);
		gst_discoverer_info_unref (info);
		return;
	} else if (result != GST_DISCOVERER_OK) {
		rb_debug ("discoverer result %d for %s (%s)",
			  result, uri, disc_err ? disc_err->message : "");
		g_clear_error (&disc_err);
		gst_discoverer_info_unref (info);
		return;
	}
	g_clear_error (&disc_err);

	audio_streams = gst_discoverer_info_get_audio_streams (info);
	if (audio_streams == NULL || has_non_image_video (info)) {
		rb_debug ("ignoring non-audio file %s", uri);
		if (audio_streams != NULL)
			gst_discoverer_stream_info_list_free (audio_streams);
		gst_discoverer_info_unref (info);
		return;
	}

	/* Determine MIME type from stream caps */
	sinfo = gst_discoverer_info_get_stream_info (info);
	if (sinfo != NULL) {
		GstCaps *caps = gst_discoverer_stream_info_get_caps (sinfo);
		if (caps != NULL) {
			if (gst_caps_get_size (caps) > 0)
				md->priv->type = g_strdup (gst_structure_get_name (gst_caps_get_structure (caps, 0)));
			gst_caps_unref (caps);
		}
		gst_discoverer_stream_info_unref (sinfo);
	}
	if (md->priv->type == NULL)
		md->priv->type = g_strdup ("audio/x-unknown");

	tags = gst_discoverer_info_get_tags (info);
	if (tags != NULL)
		gst_tag_list_foreach (tags, rb_metadata_gst_load_tag, md);

	/* Duration fallback from discoverer info */
	duration = gst_discoverer_info_get_duration (info);
	if (GST_CLOCK_TIME_IS_VALID (duration)
	    && g_hash_table_lookup (md->priv->metadata, GINT_TO_POINTER (RB_METADATA_FIELD_DURATION)) == NULL) {
		GValue *newval = g_new0 (GValue, 1);
		g_value_init (newval, G_TYPE_LONG);
		g_value_set_long (newval, (glong) (duration / GST_SECOND));
		g_hash_table_insert (md->priv->metadata,
				     GINT_TO_POINTER (RB_METADATA_FIELD_DURATION),
				     newval);
	}

	/* Bitrate fallback from first audio stream */
	if (g_hash_table_lookup (md->priv->metadata, GINT_TO_POINTER (RB_METADATA_FIELD_BITRATE)) == NULL) {
		GstDiscovererAudioInfo *ainfo = GST_DISCOVERER_AUDIO_INFO (audio_streams->data);
		guint bitrate = gst_discoverer_audio_info_get_bitrate (ainfo);
		if (bitrate > 0) {
			GValue *newval = g_new0 (GValue, 1);
			g_value_init (newval, G_TYPE_INT);
			g_value_set_int (newval, (gint) (bitrate / 1000));
			g_hash_table_insert (md->priv->metadata,
					     GINT_TO_POINTER (RB_METADATA_FIELD_BITRATE),
					     newval);
		}
	}

	gst_discoverer_stream_info_list_free (audio_streams);
	gst_discoverer_info_unref (info);
}

gboolean
rb_metadata_can_save (RBMetaData *md, const char *mimetype)
{
	return FALSE;
}

void
rb_metadata_save (RBMetaData *md, GError **error)
{
	g_set_error (error,
		     RB_METADATA_ERROR,
		     RB_METADATA_ERROR_UNSUPPORTED,
		     "%s",
		     _("Tag saving is not supported."));
}

gboolean
rb_metadata_get (RBMetaData *md, RBMetaDataField field,
		 GValue *ret)
{
	GValue *val;

	if (md->priv->metadata == NULL)
		return FALSE;

	val = g_hash_table_lookup (md->priv->metadata, GINT_TO_POINTER (field));
	if (val != NULL) {
		g_value_init (ret, G_VALUE_TYPE (val));
		g_value_copy (val, ret);
		return TRUE;
	}
	return FALSE;
}

const char *
rb_metadata_get_mime (RBMetaData *md)
{
	return md->priv->type;
}

gboolean
rb_metadata_set (RBMetaData *md, RBMetaDataField field,
		 const GValue *val)
{
	GValue *newval;
	GType type;

	switch (field)
	{
	case RB_METADATA_FIELD_TITLE:
	case RB_METADATA_FIELD_ARTIST:
	case RB_METADATA_FIELD_ALBUM:
	case RB_METADATA_FIELD_GENRE:
		break;
	default:
		return FALSE;
	}

	type = rb_metadata_get_field_type (md, field);
	g_return_val_if_fail (type == G_VALUE_TYPE (val), FALSE);

	if (md->priv->metadata == NULL) {
		md->priv->metadata = g_hash_table_new_full (g_direct_hash, g_direct_equal,
							    NULL, (GDestroyNotify) free_gvalue);
	}

	newval = g_new0 (GValue, 1);
	g_value_init (newval, type);
	g_value_copy (val, newval);
	g_hash_table_insert (md->priv->metadata, GINT_TO_POINTER (field), newval);
	return TRUE;
}
