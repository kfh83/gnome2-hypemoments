/* Loading SVG files into pixbufs through librsvg's current API. */
#ifndef GNOME_COMPAT_SVG_PIXBUF_H
#define GNOME_COMPAT_SVG_PIXBUF_H

#include <gdk-pixbuf/gdk-pixbuf.h>

G_BEGIN_DECLS

/* Each function gives the same pixbuf as the librsvg function it is named after, which librsvg deprecates. */

/* Like rsvg_pixbuf_from_file: the document at its own size. */
GdkPixbuf *gnome_compat_svg_load (const char *path, GError **error);

/* Like rsvg_pixbuf_from_file_at_max_size: scaled uniformly, up or down, to fit max_width by max_height. */
GdkPixbuf *gnome_compat_svg_load_at_max_size (const char *path, gint32 max_width, gint32 max_height, GError **error);

/* Like rsvg_pixbuf_from_file_at_zoom_with_max: scaled by the zoom factors, then scaled down uniformly when that is
 * larger than max_width by max_height. */
GdkPixbuf *gnome_compat_svg_load_at_zoom_with_max (const char *path, double zoom_x, double zoom_y,
						    gint32 max_width, gint32 max_height, GError **error);

G_END_DECLS

#endif
