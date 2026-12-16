/* The sizes and pixels follow the pixbuf functions of librsvg 2.60, librsvg-c/src/pixbuf_utils.rs and sizing.rs. */
#include "svg-pixbuf.h"

#include <librsvg/rsvg.h>
#include <math.h>
#include <string.h>

/* librsvg's handles use 90 DPI, and an SVG root element starts with a font size of 12 pixels. */
#define SVG_DPI 90.0
#define SVG_FONT_SIZE 12.0

typedef enum {
	SIZE_NATURAL,
	SIZE_FIT_MAX,
	SIZE_ZOOM_MAX,
} SizeMode;

typedef struct {
	SizeMode mode;
	double zoom_x;
	double zoom_y;
	gint32 max_width;
	gint32 max_height;
} Size;

/* A root width or height that isn't a percentage, in pixels. */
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

/* The size the scaling starts from: the intrinsic size, the viewBox when the width or height is a percentage, or else
 * the ink extent of the whole document. An em or ex in a root size next to a percentage uses the initial font size,
 * because librsvg's API doesn't give the root element's own. */
static gboolean
get_document_size (RsvgHandle *handle, double *width, double *height, GError **error)
{
	if (rsvg_handle_get_intrinsic_size_in_pixels (handle, width, height))
		return TRUE;

	gboolean has_width, has_height, has_viewbox;
	RsvgLength length_width, length_height;
	RsvgRectangle viewbox;
	rsvg_handle_get_intrinsic_dimensions (handle, &has_width, &length_width, &has_height, &length_height,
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

	RsvgRectangle unit_viewport = { 0.0, 0.0, 1.0, 1.0 };
	RsvgRectangle ink, logical;
	if (!rsvg_handle_get_geometry_for_layer (handle, NULL, &unit_viewport, &ink, &logical, error))
		return FALSE;
	*width = ink.width;
	*height = ink.height;
	return TRUE;
}

static void
get_final_size (double document_width, double document_height, const Size *size, double *width, double *height)
{
	if (document_width == 0.0 || document_height == 0.0) {
		*width = 0.0;
		*height = 0.0;
		return;
	}

	switch (size->mode) {
	case SIZE_NATURAL:
		*width = document_width;
		*height = document_height;
		break;
	case SIZE_FIT_MAX: {
		double zoom = MIN (size->max_width / document_width, size->max_height / document_height);
		*width = zoom * document_width;
		*height = zoom * document_height;
		break;
	}
	case SIZE_ZOOM_MAX:
		*width = size->zoom_x * document_width;
		*height = size->zoom_y * document_height;
		if (*width > size->max_width || *height > size->max_height) {
			double zoom = MIN (size->max_width / *width, size->max_height / *height);
			*width *= zoom;
			*height *= zoom;
		}
		break;
	}
}

/* Undoes cairo's premultiplied alpha, rounded as librsvg does. */
static guint8
unpremultiply (guint8 value, float alpha)
{
	float result = (float) value / alpha + 0.5f;

	return result >= 255.0f ? 255 : (guint8) result;
}

static GdkPixbuf *
pixbuf_from_surface (cairo_surface_t *surface, GError **error)
{
	gint32 width = cairo_image_surface_get_width (surface);
	gint32 height = cairo_image_surface_get_height (surface);
	GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, width, height);
	if (pixbuf == NULL) {
		g_set_error_literal (error, RSVG_ERROR, RSVG_ERROR_FAILED, "[!] Not enough memory for the image");
		return NULL;
	}

	const guint8 *source = cairo_image_surface_get_data (surface);
	gint32 source_stride = cairo_image_surface_get_stride (surface);
	guint8 *target = gdk_pixbuf_get_pixels (pixbuf);
	gint32 target_stride = gdk_pixbuf_get_rowstride (pixbuf);
	for (gint32 y = 0; y < height; y++) {
		const guint8 *source_row = source + (gsize) y * source_stride;
		guint8 *target_pixel = target + (gsize) y * target_stride;
		for (gint32 x = 0; x < width; x++, target_pixel += 4) {
			/* cairo keeps each pixel as a native-endian 0xAARRGGBB word. */
			guint32 pixel;
			memcpy (&pixel, source_row + (gsize) x * 4, sizeof pixel);
			guint8 alpha = pixel >> 24;
			if (alpha == 0) {
				memset (target_pixel, 0, 4);
				continue;
			}
			float alpha_fraction = alpha / 255.0f;
			target_pixel[0] = unpremultiply ((pixel >> 16) & 0xff, alpha_fraction);
			target_pixel[1] = unpremultiply ((pixel >> 8) & 0xff, alpha_fraction);
			target_pixel[2] = unpremultiply (pixel & 0xff, alpha_fraction);
			target_pixel[3] = alpha;
		}
	}
	return pixbuf;
}

static GdkPixbuf *
render (RsvgHandle *handle, double document_width, double document_height, double width, double height,
	GError **error)
{
	/* GdkPixbuf has no empty images. */
	if (width == 0.0 || height == 0.0 || document_width == 0.0 || document_height == 0.0) {
		GdkPixbuf *pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, 1, 1);
		gdk_pixbuf_fill (pixbuf, 0);
		return pixbuf;
	}

	double surface_width = ceil (width);
	double surface_height = ceil (height);
	if (surface_width > G_MAXINT32 || surface_height > G_MAXINT32) {
		g_set_error_literal (error, RSVG_ERROR, RSVG_ERROR_FAILED, "[!] The image is too large");
		return NULL;
	}
	cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, (gint32) surface_width,
							       (gint32) surface_height);
	if (cairo_surface_status (surface) != CAIRO_STATUS_SUCCESS) {
		g_set_error (error, RSVG_ERROR, RSVG_ERROR_FAILED, "[!] Can't make the image: %s",
			     cairo_status_to_string (cairo_surface_status (surface)));
		cairo_surface_destroy (surface);
		return NULL;
	}

	/* The scale goes on the context, so the two directions can scale differently. */
	cairo_t *cr = cairo_create (surface);
	cairo_scale (cr, width / document_width, height / document_height);
	RsvgRectangle viewport = { 0.0, 0.0, document_width, document_height };
	gboolean drawn = rsvg_handle_render_document (handle, cr, &viewport, error);
	cairo_destroy (cr);

	GdkPixbuf *pixbuf = NULL;
	if (drawn) {
		cairo_surface_flush (surface);
		pixbuf = pixbuf_from_surface (surface, error);
	}
	cairo_surface_destroy (surface);
	return pixbuf;
}

static GdkPixbuf *
load (const char *path, const Size *size, GError **error)
{
	RsvgHandle *handle = rsvg_handle_new_from_file (path, error);
	if (handle == NULL)
		return NULL;

	GdkPixbuf *pixbuf = NULL;
	double document_width, document_height;
	if (get_document_size (handle, &document_width, &document_height, error)) {
		double width, height;
		get_final_size (document_width, document_height, size, &width, &height);
		pixbuf = render (handle, document_width, document_height, width, height, error);
	}
	g_object_unref (handle);
	return pixbuf;
}

GdkPixbuf *
gnome_compat_svg_load (const char *path, GError **error)
{
	g_return_val_if_fail (path != NULL, NULL);

	Size size = { .mode = SIZE_NATURAL };
	return load (path, &size, error);
}

GdkPixbuf *
gnome_compat_svg_load_at_max_size (const char *path, gint32 max_width, gint32 max_height, GError **error)
{
	g_return_val_if_fail (path != NULL, NULL);
	g_return_val_if_fail (max_width >= 1 && max_height >= 1, NULL);

	Size size = { .mode = SIZE_FIT_MAX, .max_width = max_width, .max_height = max_height };
	return load (path, &size, error);
}

GdkPixbuf *
gnome_compat_svg_load_at_zoom_with_max (const char *path, double zoom_x, double zoom_y,
					gint32 max_width, gint32 max_height, GError **error)
{
	g_return_val_if_fail (path != NULL, NULL);
	g_return_val_if_fail (zoom_x > 0.0 && zoom_y > 0.0, NULL);
	g_return_val_if_fail (max_width >= 1 && max_height >= 1, NULL);

	Size size = { .mode = SIZE_ZOOM_MAX, .zoom_x = zoom_x, .zoom_y = zoom_y,
		      .max_width = max_width, .max_height = max_height };
	return load (path, &size, error);
}
