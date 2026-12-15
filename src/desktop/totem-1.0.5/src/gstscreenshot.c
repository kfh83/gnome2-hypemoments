/* Small helper for converting video frames to GdkPixbuf
 * (c) 2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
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
#include <gst/gst.h>
#include <gst/video/video.h>
#include "gstscreenshot.h"

GdkPixbuf *
bvw_frame_conv_convert_sample (GstSample *sample)
{
  GstCaps *caps;
  GstBuffer *buffer;
  GstVideoInfo info;
  GstVideoFrame frame;
  GdkPixbuf *pixbuf;
  gint width, height, y;
  gint src_stride, dst_stride;
  guint8 *src;
  guchar *dst;
  gsize row_bytes;

  g_return_val_if_fail (sample != NULL, NULL);

  caps = gst_sample_get_caps (sample);
  buffer = gst_sample_get_buffer (sample);
  if (caps == NULL || buffer == NULL)
    return NULL;

  if (!gst_video_info_from_caps (&info, caps))
    return NULL;

  if (GST_VIDEO_INFO_FORMAT (&info) != GST_VIDEO_FORMAT_RGB)
    return NULL;

  width = GST_VIDEO_INFO_WIDTH (&info);
  height = GST_VIDEO_INFO_HEIGHT (&info);
  if (width <= 0 || height <= 0)
    return NULL;

  if (!gst_video_frame_map (&frame, &info, buffer, GST_MAP_READ))
    return NULL;

  pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, width, height);
  if (pixbuf == NULL) {
    gst_video_frame_unmap (&frame);
    return NULL;
  }

  src = GST_VIDEO_FRAME_PLANE_DATA (&frame, 0);
  src_stride = GST_VIDEO_FRAME_PLANE_STRIDE (&frame, 0);
  dst = gdk_pixbuf_get_pixels (pixbuf);
  dst_stride = gdk_pixbuf_get_rowstride (pixbuf);
  row_bytes = (gsize) width * 3;

  for (y = 0; y < height; y++) {
    memcpy (dst + (gsize) y * (gsize) dst_stride,
            src + (gsize) y * (gsize) src_stride,
            row_bytes);
  }

  gst_video_frame_unmap (&frame);

  return pixbuf;
}

GdkPixbuf *
bvw_frame_conv_get_pixbuf (GstElement *play)
{
  GstCaps *caps;
  GstSample *sample = NULL;
  GdkPixbuf *pixbuf;

  g_return_val_if_fail (GST_IS_ELEMENT (play), NULL);

  caps = gst_caps_new_simple ("video/x-raw",
                              "format", G_TYPE_STRING, "RGB",
                              "pixel-aspect-ratio", GST_TYPE_FRACTION, 1, 1,
                              NULL);
  g_signal_emit_by_name (play, "convert-sample", caps, &sample);
  gst_caps_unref (caps);

  if (sample == NULL)
    return NULL;

  pixbuf = bvw_frame_conv_convert_sample (sample);
  gst_sample_unref (sample);

  return pixbuf;
}
