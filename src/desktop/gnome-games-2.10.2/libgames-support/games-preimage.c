/* games-preimage.c
   Copyright 2004 Richard Hoelscher
   
   This library is free software; you can redistribute it and'or modify
   it under the terms of the GNU Library General Public License as published 
   by the Free Software Foundation; either version 2, or (at your option)
   any later version.
   
   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Library General Public License for more details.

   You should have received a copy of the GNU Library General Public License
   along with this library; if not, write to the Free Software
   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.  */

/* Authors:   Richard Hoelscher <rah@rahga.com> */

/* Cache raster and vector images and render them to a specific size. */

#include "config.h"

#include <math.h>
#include <string.h>

#include <glib.h>
#include <glib/gi18n-lib.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <cairo.h>
#include <librsvg/rsvg.h>

#include "games-preimage.h"

#define SVG_DPI 90.0
#define SVG_FONT_SIZE 12.0

typedef struct _GamesPreimagePrivate {
  RsvgHandle *rsvg_handle;
  double      doc_width;
  double      doc_height;
} GamesPreimagePrivate;

G_DEFINE_TYPE_WITH_PRIVATE (GamesPreimage, games_preimage, G_TYPE_OBJECT)

static double
length_in_pixels (RsvgLength length)
{
  switch (length.unit) {
  case RSVG_UNIT_PX:
    return length.length;
  case RSVG_UNIT_EM:
    return length.length * SVG_FONT_SIZE;
  case RSVG_UNIT_EX:
  case RSVG_UNIT_CH:
    return length.length * SVG_FONT_SIZE / 2.0;
  case RSVG_UNIT_IN:
    return length.length * SVG_DPI;
  case RSVG_UNIT_CM:
    return length.length * SVG_DPI / 2.54;
  case RSVG_UNIT_MM:
    return length.length * SVG_DPI / 25.4;
  case RSVG_UNIT_PT:
    return length.length * SVG_DPI / 72.0;
  case RSVG_UNIT_PC:
    return length.length * SVG_DPI / 6.0;
  case RSVG_UNIT_PERCENT:
    break;
  }
  g_return_val_if_reached (0.0);
}

static gboolean
get_document_size (RsvgHandle *handle, double *width, double *height, GError **error)
{
  gboolean has_width, has_height, has_viewbox;
  RsvgLength length_width, length_height;
  RsvgRectangle viewbox;
  RsvgRectangle unit_viewport = { 0.0, 0.0, 1.0, 1.0 };
  RsvgRectangle ink, logical;

  if (rsvg_handle_get_intrinsic_size_in_pixels (handle, width, height))
    return TRUE;

  rsvg_handle_get_intrinsic_dimensions (handle, &has_width, &length_width,
                                        &has_height, &length_height,
                                        &has_viewbox, &viewbox);
  if (has_viewbox) {
    if (viewbox.width == 0.0 || viewbox.height == 0.0) {
      *width = 0.0;
      *height = 0.0;
    } else if (length_width.unit == RSVG_UNIT_PERCENT && length_height.unit == RSVG_UNIT_PERCENT) {
      *width = viewbox.width;
      *height = viewbox.height;
    } else if (length_height.unit == RSVG_UNIT_PERCENT) {
      *width = length_in_pixels (length_width);
      *height = *width * viewbox.height / viewbox.width;
    } else {
      *height = length_in_pixels (length_height);
      *width = *height * viewbox.width / viewbox.height;
    }
    return TRUE;
  }

  if (!rsvg_handle_get_geometry_for_layer (handle, NULL, &unit_viewport, &ink, &logical, error))
    return FALSE;

  *width = ink.width;
  *height = ink.height;
  return TRUE;
}

static guint8
unpremultiply (guint8 value, float alpha)
{
  float result = (float) value / alpha + 0.5f;

  return result >= 255.0f ? 255 : (guint8) result;
}

static GdkPixbuf *
pixbuf_from_surface (cairo_surface_t *surface, GError **error)
{
  gint width = cairo_image_surface_get_width (surface);
  gint height = cairo_image_surface_get_height (surface);
  GdkPixbuf *pixbuf;
  const guint8 *source;
  gint source_stride;
  guint8 *target;
  gint target_stride;
  gint x, y;

  pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, width, height);
  if (pixbuf == NULL) {
    g_set_error_literal (error, GDK_PIXBUF_ERROR, GDK_PIXBUF_ERROR_INSUFFICIENT_MEMORY,
                         _("Image rendering failed."));
    return NULL;
  }

  source = cairo_image_surface_get_data (surface);
  source_stride = cairo_image_surface_get_stride (surface);
  target = gdk_pixbuf_get_pixels (pixbuf);
  target_stride = gdk_pixbuf_get_rowstride (pixbuf);

  for (y = 0; y < height; y++) {
    const guint8 *source_row = source + (gsize) y * source_stride;
    guint8 *target_pixel = target + (gsize) y * target_stride;
    for (x = 0; x < width; x++, target_pixel += 4) {
      guint32 pixel;
      guint8 alpha;
      float alpha_fraction;

      memcpy (&pixel, source_row + (gsize) x * 4, sizeof pixel);
      alpha = pixel >> 24;
      if (alpha == 0) {
        memset (target_pixel, 0, 4);
        continue;
      }
      alpha_fraction = alpha / 255.0f;
      target_pixel[0] = unpremultiply ((pixel >> 16) & 0xff, alpha_fraction);
      target_pixel[1] = unpremultiply ((pixel >> 8) & 0xff, alpha_fraction);
      target_pixel[2] = unpremultiply (pixel & 0xff, alpha_fraction);
      target_pixel[3] = alpha;
    }
  }

  return pixbuf;
}

static GdkPixbuf *
render_svg_to_pixbuf (RsvgHandle *handle,
                      double      doc_width,
                      double      doc_height,
                      gint        width,
                      gint        height,
                      GError    **error)
{
  cairo_surface_t *surface;
  cairo_t *cr;
  RsvgRectangle viewport;
  gboolean drawn;
  GdkPixbuf *pixbuf = NULL;

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);
  if (cairo_surface_status (surface) != CAIRO_STATUS_SUCCESS) {
    g_set_error (error, RSVG_ERROR, RSVG_ERROR_FAILED,
                 "Image rendering failed: %s",
                 cairo_status_to_string (cairo_surface_status (surface)));
    cairo_surface_destroy (surface);
    return NULL;
  }

  cr = cairo_create (surface);
  if (doc_width > 0.0 && doc_height > 0.0) {
    cairo_scale (cr, (double) width / doc_width, (double) height / doc_height);
    viewport.x = 0.0;
    viewport.y = 0.0;
    viewport.width = doc_width;
    viewport.height = doc_height;
  } else {
    viewport.x = 0.0;
    viewport.y = 0.0;
    viewport.width = (double) width;
    viewport.height = (double) height;
  }

  drawn = rsvg_handle_render_document (handle, cr, &viewport, error);
  cairo_destroy (cr);

  if (drawn) {
    cairo_surface_flush (surface);
    pixbuf = pixbuf_from_surface (surface, error);
  }
  cairo_surface_destroy (surface);

  return pixbuf;
}

static void
games_preimage_init (GamesPreimage *preimage)
{
  GamesPreimagePrivate *priv = games_preimage_get_instance_private (preimage);

  preimage->scalable  = FALSE;
  preimage->srcsize   = 0;
  preimage->width     = 0;
  preimage->height    = 0;
  preimage->pixbuf    = NULL;
  preimage->srcbuffer = NULL;

  priv->rsvg_handle = NULL;
  priv->doc_width   = 0.0;
  priv->doc_height  = 0.0;
}

static void
games_preimage_finalize (GObject *object)
{
  GamesPreimage *preimage = GAMES_PREIMAGE (object);
  GamesPreimagePrivate *priv = games_preimage_get_instance_private (preimage);

  g_free (preimage->srcbuffer);
  preimage->srcbuffer = NULL;

  if (preimage->pixbuf != NULL) {
    g_object_unref (preimage->pixbuf);
    preimage->pixbuf = NULL;
  }

  if (priv->rsvg_handle != NULL) {
    g_object_unref (priv->rsvg_handle);
    priv->rsvg_handle = NULL;
  }

  G_OBJECT_CLASS (games_preimage_parent_class)->finalize (object);
}

static void
games_preimage_class_init (GamesPreimageClass *klass)
{
  GObjectClass *oclass = G_OBJECT_CLASS (klass);
  oclass->finalize = games_preimage_finalize;
}

GamesPreimage *
games_preimage_new (void)
{
  return GAMES_PREIMAGE (g_object_new (GAMES_TYPE_PREIMAGE, NULL));
}

/* games_preimage_render:
 * Create a GdkPixbuf from a GamesPreimage at the specified
 * width and height. */
GdkPixbuf *
games_preimage_render (GamesPreimage *preimage,
                       gint           width,
                       gint           height,
                       GError       **error)
{
  GamesPreimagePrivate *priv;

  g_return_val_if_fail (width > 0 && height > 0, NULL);
  g_return_val_if_fail (preimage != NULL, NULL);

  priv = games_preimage_get_instance_private (preimage);

  if (preimage->scalable && priv->rsvg_handle != NULL) {
    return render_svg_to_pixbuf (priv->rsvg_handle,
                                 priv->doc_width, priv->doc_height,
                                 width, height, error);
  }

  if (preimage->pixbuf != NULL) {
    return gdk_pixbuf_scale_simple (preimage->pixbuf,
                                    width, height,
                                    GDK_INTERP_BILINEAR);
  }

  return NULL;
}

/* games_preimage_new_from_file:
 * Take a filename and use it to create a GamesPreimage, which can
 * be used to render a GdkPixbuf later. */
GamesPreimage *
games_preimage_new_from_file (const gchar *filename,
                              GError     **error)
{
  GamesPreimage *preimage;
  GdkPixbufFormat *format;
  gint info_width = 0, info_height = 0;

  g_return_val_if_fail (filename != NULL, NULL);

  format = gdk_pixbuf_get_file_info (filename, &info_width, &info_height);
  if (format != NULL && !gdk_pixbuf_format_is_scalable (format)) {
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file (filename, error);
    if (pixbuf == NULL)
      return NULL;

    preimage = games_preimage_new ();
    preimage->scalable = FALSE;
    preimage->pixbuf   = pixbuf;
    preimage->width    = gdk_pixbuf_get_width (pixbuf);
    preimage->height   = gdk_pixbuf_get_height (pixbuf);
    return preimage;
  } else {
    GamesPreimagePrivate *priv;
    RsvgHandle *handle;
    double doc_width = 0.0, doc_height = 0.0;

    handle = rsvg_handle_new_from_file (filename, error);
    if (handle == NULL)
      return NULL;

    if (!get_document_size (handle, &doc_width, &doc_height, error)) {
      g_object_unref (handle);
      return NULL;
    }

    preimage = games_preimage_new ();
    priv = games_preimage_get_instance_private (preimage);
    priv->rsvg_handle  = handle;
    priv->doc_width    = doc_width;
    priv->doc_height   = doc_height;
    preimage->scalable = TRUE;
    preimage->width    = doc_width > 0.0 ? (gint) ceil (doc_width) : 1;
    preimage->height   = doc_height > 0.0 ? (gint) ceil (doc_height) : 1;
    return preimage;
  }
}

gboolean
games_preimage_is_scalable (GamesPreimage *preimage)
{
  g_return_val_if_fail (preimage != NULL, FALSE);
  return preimage->scalable;
}

gint
games_preimage_get_width (GamesPreimage *preimage)
{
  g_return_val_if_fail (preimage != NULL, 0);
  return preimage->width;
}

gint
games_preimage_get_height (GamesPreimage *preimage)
{
  g_return_val_if_fail (preimage != NULL, 0);
  return preimage->height;
}

GdkPixbuf *
games_preimage_render_unscaled_pixbuf (GamesPreimage *preimage)
{
  GdkPixbuf *unscaled_pixbuf;

  g_return_val_if_fail (preimage != NULL, NULL);

  if ((unscaled_pixbuf = preimage->pixbuf) != NULL) {
    g_object_ref (unscaled_pixbuf);
  } else {
    unscaled_pixbuf = games_preimage_render (preimage, preimage->width,
                                             preimage->height, NULL);
  }

  return unscaled_pixbuf;
}
