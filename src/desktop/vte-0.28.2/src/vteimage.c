/*
 * vteimage.c - In-terminal image rendering (Sixel, Kitty, iTerm2) for vte-gnome2.
 *
 * Supports:
 *  - DEC Sixel Graphics (DCS P1;P2;P3 q ... ST)
 *  - Kitty Graphics Protocol (APC G key=val,...;base64 ST)
 *  - iTerm2 Inline Images (OSC 1337 ; File=...:base64 BEL/ST)
 */

#include <config.h>

#include "vteimage.h"
#include "vte-private.h"
#include "vtedraw.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gio/gio.h>

#define VTE_IMAGE_MAX_DIM        4096
#define VTE_IMAGE_MAX_PLACEMENTS 64
#define VTE_IMAGE_MAX_CACHED     32
#define VTE_IMAGE_MAX_BYTES      (32U * 1024U * 1024U)

/* One row of a placed image, or the part of it whose cells still show the image. */
typedef struct {
	cairo_surface_t *surface;
	guint32          image_id;
	guint            placement;     /* serial number of the placement this was cut from */
	glong            row;
	glong            col;
	gint             cols;
	gint             row_index;     /* cell offset inside the placement */
	gint             col_index;
	gint             pixel_width;   /* size of the whole placement at the cell size below */
	gint             pixel_height;
	gint             cell_width;
	gint             cell_height;
} VteImageStrip;

struct _VteScreenImages {
	GPtrArray *strips;
	glong      max_row;         /* no strip lies below this row */
	guint      next_placement;
};

/* An image a program gave an id to. */
typedef struct {
	cairo_surface_t *surface;
	/* The box of cells that placeholder cells show the image in, or 0 when it has none. */
	gint             virtual_cols;
	gint             virtual_rows;
} VteStoredImage;

struct _VteImageStore {
	GHashTable *cache; /* guint32 id -> VteStoredImage* */
	GQueue     *lru;   /* guint32 ids in insertion/LRU order */

	/* In-progress chunked Kitty transmission */
	gboolean    chunk_active;
	char        chunk_action;
	int         chunk_format;
	char        chunk_medium;
	char        chunk_compression;
	int         chunk_src_w;
	int         chunk_src_h;
	int         chunk_cols;
	int         chunk_rows;
	int         chunk_quiet;
	int         chunk_no_move;
	int         chunk_virtual;
	guint32     chunk_id;
	GByteArray *chunk_data;
};

static void
strip_free (gpointer data)
{
	VteImageStrip *strip = data;
	cairo_surface_destroy (strip->surface);
	g_slice_free (VteImageStrip, strip);
}

static VteScreenImages *
screen_images_ensure (VteScreen *screen)
{
	if (screen->images == NULL) {
		screen->images = g_slice_new0 (VteScreenImages);
		screen->images->strips = g_ptr_array_new_with_free_func (strip_free);
		screen->images->max_row = -1;
	}
	return screen->images;
}

static void
screen_images_update_max_row (VteScreenImages *images)
{
	guint i;

	images->max_row = -1;
	for (i = 0; i < images->strips->len; i++) {
		VteImageStrip *strip = g_ptr_array_index (images->strips, i);
		images->max_row = MAX (images->max_row, strip->row);
	}
}

void
_vte_screen_images_free (VteScreenImages *images)
{
	if (images == NULL)
		return;
	g_ptr_array_unref (images->strips);
	g_slice_free (VteScreenImages, images);
}

static void
stored_image_free (gpointer data)
{
	VteStoredImage *image = data;
	cairo_surface_destroy (image->surface);
	g_slice_free (VteStoredImage, image);
}

VteImageStore *
_vte_image_store_new (void)
{
	VteImageStore *store = g_slice_new0 (VteImageStore);
	store->cache = g_hash_table_new_full (g_direct_hash, g_direct_equal,
					      NULL, stored_image_free);
	store->lru = g_queue_new ();
	return store;
}

static void
image_store_reset_chunk (VteImageStore *store)
{
	if (store == NULL)
		return;
	store->chunk_active = FALSE;
	if (store->chunk_data != NULL) {
		g_byte_array_unref (store->chunk_data);
		store->chunk_data = NULL;
	}
}

void
_vte_image_store_free (VteImageStore *store)
{
	if (store == NULL)
		return;
	image_store_reset_chunk (store);
	if (store->cache != NULL)
		g_hash_table_destroy (store->cache);
	if (store->lru != NULL)
		g_queue_free (store->lru);
	g_slice_free (VteImageStore, store);
}

static void
image_store_put (VteImageStore *store, guint32 id, cairo_surface_t *surface)
{
	VteStoredImage *image;

	if (store == NULL || id == 0 || surface == NULL)
		return;

	g_queue_remove (store->lru, GUINT_TO_POINTER (id));
	while (g_hash_table_size (store->cache) >= VTE_IMAGE_MAX_CACHED &&
	       !g_queue_is_empty (store->lru)) {
		gpointer oldest = g_queue_pop_head (store->lru);
		g_hash_table_remove (store->cache, oldest);
	}
	image = g_slice_new0 (VteStoredImage);
	image->surface = cairo_surface_reference (surface);
	g_hash_table_replace (store->cache, GUINT_TO_POINTER (id), image);
	g_queue_push_tail (store->lru, GUINT_TO_POINTER (id));
}

gboolean
_vte_image_store_has_images (VteImageStore *store)
{
	return store != NULL && g_hash_table_size (store->cache) > 0;
}

/* Finds the image that placeholder cells with this id show, and the box of cells they show it in. */
gboolean
_vte_image_store_get_virtual (VteImageStore *store, guint32 id, cairo_surface_t **surface,
			      gint *cols, gint *rows)
{
	VteStoredImage *image = g_hash_table_lookup (store->cache, GUINT_TO_POINTER (id));

	if (image == NULL || image->virtual_cols <= 0)
		return FALSE;
	*surface = image->surface;
	*cols = image->virtual_cols;
	*rows = image->virtual_rows;
	return TRUE;
}

/* Gives a stored image the box of cells that placeholder cells show it in.  Without a size from the program the box
 * is as many cells as the image covers at its own size. */
static void
stored_image_set_virtual (VteTerminal *terminal, VteStoredImage *image, gint cols, gint rows)
{
	gint cw = MAX (1, terminal->char_width);
	gint ch = MAX (1, terminal->char_height);
	gint surface_w = cairo_image_surface_get_width (image->surface);
	gint surface_h = cairo_image_surface_get_height (image->surface);

	if (cols <= 0 && rows <= 0) {
		cols = (surface_w + cw - 1) / cw;
		rows = (surface_h + ch - 1) / ch;
	} else if (cols <= 0) {
		cols = (gint) (((double) surface_w * (double) (rows * ch) / (double) surface_h + cw - 1) / cw);
	} else if (rows <= 0) {
		rows = (gint) (((double) surface_h * (double) (cols * cw) / (double) surface_w + ch - 1) / ch);
	}
	image->virtual_cols = CLAMP (cols, 1, VTE_IMAGE_MAX_DIM);
	image->virtual_rows = CLAMP (rows, 1, VTE_IMAGE_MAX_DIM);

	/* Placeholder cells for it may already be on screen. */
	_vte_invalidate_all (terminal);
}

void
_vte_screen_images_clear (VteTerminal *terminal, gpointer screen_ptr)
{
	VteScreen *screen = screen_ptr;
	if (screen == NULL || screen->images == NULL)
		return;
	g_ptr_array_set_size (screen->images->strips, 0);
	screen->images->max_row = -1;
	if (terminal != NULL)
		_vte_invalidate_all (terminal);
}

void
_vte_screen_images_prune (gpointer screen_ptr, glong min_row)
{
	VteScreen *screen = screen_ptr;
	guint i;

	if (screen == NULL || screen->images == NULL)
		return;

	for (i = 0; i < screen->images->strips->len; ) {
		VteImageStrip *strip = g_ptr_array_index (screen->images->strips, i);
		if (strip->row < min_row) {
			g_ptr_array_remove_index_fast (screen->images->strips, i);
		} else {
			i++;
		}
	}
	screen_images_update_max_row (screen->images);
}

/* Stops showing images in the cells of one row from start_col up to, but not including, end_col. */
void
_vte_screen_images_erase_cells (VteTerminal *terminal, gpointer screen_ptr,
				glong row, glong start_col, glong end_col)
{
	VteScreen *screen = screen_ptr;
	VteScreenImages *images = screen->images;
	gboolean removed_any = FALSE;
	guint i;

	if (images == NULL || row > images->max_row || start_col >= end_col)
		return;

	for (i = 0; i < images->strips->len; ) {
		VteImageStrip *strip = g_ptr_array_index (images->strips, i);
		glong strip_end = strip->col + strip->cols;

		if (strip->row != row || strip->col >= end_col || strip_end <= start_col) {
			i++;
			continue;
		}
		_vte_invalidate_cells (terminal, strip->col, strip->cols, row, 1);
		if (strip_end > end_col) {
			/* The cells right of the erased range keep the image. */
			VteImageStrip *right = g_slice_dup (VteImageStrip, strip);
			cairo_surface_reference (right->surface);
			right->col_index += (gint) (end_col - strip->col);
			right->cols = (gint) (strip_end - end_col);
			right->col = end_col;
			g_ptr_array_add (images->strips, right);
		}
		if (strip->col < start_col) {
			strip->cols = (gint) (start_col - strip->col);
			i++;
		} else {
			g_ptr_array_remove_index_fast (images->strips, i);
			removed_any = TRUE;
		}
	}
	if (removed_any)
		screen_images_update_max_row (images);
}

/* Moves the images along when a row is inserted at position and the rows from there on move down. */
void
_vte_screen_images_row_inserted (gpointer screen_ptr, glong position)
{
	VteScreen *screen = screen_ptr;
	VteScreenImages *images = screen->images;
	guint i;

	if (images == NULL || position > images->max_row)
		return;

	for (i = 0; i < images->strips->len; i++) {
		VteImageStrip *strip = g_ptr_array_index (images->strips, i);
		if (strip->row >= position)
			strip->row++;
	}
	images->max_row++;
}

/* Moves the images along when the row at position is removed and the rows below it move up. */
void
_vte_screen_images_row_removed (gpointer screen_ptr, glong position)
{
	VteScreen *screen = screen_ptr;
	VteScreenImages *images = screen->images;
	guint i;

	if (images == NULL || position > images->max_row)
		return;

	for (i = 0; i < images->strips->len; ) {
		VteImageStrip *strip = g_ptr_array_index (images->strips, i);
		if (strip->row == position) {
			g_ptr_array_remove_index_fast (images->strips, i);
			continue;
		}
		if (strip->row > position)
			strip->row--;
		i++;
	}
	screen_images_update_max_row (images);
}

static void
screen_images_remove_placement (VteScreenImages *images, guint placement)
{
	guint i;

	for (i = 0; i < images->strips->len; ) {
		VteImageStrip *strip = g_ptr_array_index (images->strips, i);
		if (strip->placement == placement)
			g_ptr_array_remove_index_fast (images->strips, i);
		else
			i++;
	}
	screen_images_update_max_row (images);
}

/* Counts the placements that still show in at least one cell, and finds the oldest of them. */
static guint
screen_images_count_placements (VteScreenImages *images, guint *oldest)
{
	GHashTable *seen = g_hash_table_new (g_direct_hash, g_direct_equal);
	guint i, count;

	for (i = 0; i < images->strips->len; i++) {
		VteImageStrip *strip = g_ptr_array_index (images->strips, i);
		if (g_hash_table_add (seen, GUINT_TO_POINTER (strip->placement)) &&
		    oldest != NULL &&
		    (g_hash_table_size (seen) == 1 || strip->placement < *oldest))
			*oldest = strip->placement;
	}
	count = g_hash_table_size (seen);
	g_hash_table_destroy (seen);
	return count;
}

guint
_vte_screen_images_count (gpointer screen_ptr)
{
	VteScreen *screen = screen_ptr;
	if (screen == NULL || screen->images == NULL)
		return 0;
	return screen_images_count_placements (screen->images, NULL);
}

void
_vte_screen_images_paint (VteTerminal *terminal, gpointer screen_ptr,
			  const GdkRectangle *area)
{
	VteScreen *screen = screen_ptr;
	guint i;
	glong scroll_delta;
	gint cw, ch, left, top;

	if (screen == NULL || screen->images == NULL || screen->images->strips->len == 0)
		return;

	scroll_delta = screen->scroll_delta;
	cw = MAX (1, terminal->char_width);
	ch = MAX (1, terminal->char_height);
	left = terminal->pvt->inner_border.left;
	top = terminal->pvt->inner_border.top;

	for (i = 0; i < screen->images->strips->len; i++) {
		VteImageStrip *strip = g_ptr_array_index (screen->images->strips, i);
		GdkRectangle cells;
		gint x, y, w, h;

		cells.x = left + (gint) (strip->col * cw);
		cells.y = top + (gint) ((strip->row - scroll_delta) * ch);
		cells.width = strip->cols * cw;
		cells.height = ch;

		if (area != NULL) {
			if (cells.x + cells.width <= area->x || cells.y + cells.height <= area->y ||
			    cells.x >= area->x + area->width || cells.y >= area->y + area->height) {
				continue;
			}
		}

		/* The whole placement, scaled along with the cells, of which only this strip's cells are drawn. */
		x = cells.x - strip->col_index * cw;
		y = cells.y - strip->row_index * ch;
		w = (gint) ((double) strip->pixel_width * (double) cw / (double) strip->cell_width + 0.5);
		h = (gint) ((double) strip->pixel_height * (double) ch / (double) strip->cell_height + 0.5);

		_vte_draw_surface (terminal->pvt->draw, strip->surface, x, y, w, h, &cells);
	}
}

static void
place_surface (VteTerminal     *terminal,
	       cairo_surface_t *surface,
	       guint32          image_id,
	       gint             req_cols,
	       gint             req_rows,
	       gboolean         move_cursor)
{
	VteScreen *screen = terminal->pvt->screen;
	VteScreenImages *images;
	guint placement, oldest = 0;
	glong col = screen->cursor_current.col;
	gint sw, sh, cw, ch, cols, rows, pw, ph, i;

	if (surface == NULL || screen == NULL)
		return;

	sw = cairo_image_surface_get_width (surface);
	sh = cairo_image_surface_get_height (surface);
	if (sw <= 0 || sh <= 0)
		return;

	cw = MAX (1, terminal->char_width);
	ch = MAX (1, terminal->char_height);

	if (req_cols > 0 && req_rows > 0) {
		cols = MIN (req_cols, terminal->column_count);
		rows = MIN (req_rows, 256);
		pw = cols * cw;
		ph = rows * ch;
	} else if (req_cols > 0) {
		cols = MIN (req_cols, terminal->column_count);
		pw = cols * cw;
		ph = MAX (1, (gint) ((double) sh * (double) pw / (double) sw + 0.5));
		rows = MAX (1, (ph + ch - 1) / ch);
	} else if (req_rows > 0) {
		rows = MIN (req_rows, 256);
		ph = rows * ch;
		pw = MAX (1, (gint) ((double) sw * (double) ph / (double) sh + 0.5));
		cols = MAX (1, (pw + cw - 1) / cw);
	} else {
		gint max_w = MAX (1, (gint) (terminal->column_count - screen->cursor_current.col)) * cw;
		pw = sw;
		ph = sh;
		if (pw > max_w) {
			ph = MAX (1, (gint) ((double) ph * (double) max_w / (double) pw + 0.5));
			pw = max_w;
		}
		cols = MAX (1, (pw + cw - 1) / cw);
		rows = MAX (1, (ph + ch - 1) / ch);
	}

	images = screen_images_ensure (screen);
	_vte_screen_images_prune (screen, _vte_ring_delta (screen->row_data));
	while (screen_images_count_placements (images, &oldest) >= VTE_IMAGE_MAX_PLACEMENTS) {
		screen_images_remove_placement (images, oldest);
	}

	placement = images->next_placement++;
	for (i = 0; i < rows; i++) {
		VteImageStrip *strip;
		glong row = screen->cursor_current.row;

		if (!move_cursor) {
			/* Without the cursor nothing scrolls, so the image ends at the bottom of the screen. */
			row += i;
			if (row >= screen->insert_delta + terminal->row_count)
				break;
		}

		/* The new image replaces whatever these cells showed. */
		_vte_screen_images_erase_cells (terminal, screen, row, col, col + cols);

		strip = g_slice_new0 (VteImageStrip);
		strip->surface = cairo_surface_reference (surface);
		strip->image_id = image_id;
		strip->placement = placement;
		strip->row = row;
		strip->col = col;
		strip->cols = cols;
		strip->row_index = i;
		strip->pixel_width = pw;
		strip->pixel_height = ph;
		strip->cell_width = cw;
		strip->cell_height = ch;
		g_ptr_array_add (images->strips, strip);
		images->max_row = MAX (images->max_row, row);

		/* Each row is placed before the cursor leaves it, so a scroll at the bottom takes the row along. */
		if (move_cursor)
			_vte_terminal_cursor_down (terminal);
	}
	if (move_cursor)
		screen->cursor_current.col = 0;

	_vte_invalidate_all (terminal);
}

static cairo_surface_t *
surface_from_pixbuf (GdkPixbuf *pixbuf)
{
	int w, h, stride, n_channels, y, x;
	const guchar *src;
	guchar *dst;
	cairo_surface_t *surface;
	int dst_stride;

	if (pixbuf == NULL)
		return NULL;

	w = gdk_pixbuf_get_width (pixbuf);
	h = gdk_pixbuf_get_height (pixbuf);
	if (w <= 0 || h <= 0 || w > VTE_IMAGE_MAX_DIM || h > VTE_IMAGE_MAX_DIM)
		return NULL;

	surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, w, h);
	if (cairo_surface_status (surface) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy (surface);
		return NULL;
	}

	stride = gdk_pixbuf_get_rowstride (pixbuf);
	n_channels = gdk_pixbuf_get_n_channels (pixbuf);
	src = gdk_pixbuf_get_pixels (pixbuf);
	dst = cairo_image_surface_get_data (surface);
	dst_stride = cairo_image_surface_get_stride (surface);

	for (y = 0; y < h; y++) {
		const guchar *s = src + y * stride;
		guint32 *d = (guint32 *) (dst + y * dst_stride);
		for (x = 0; x < w; x++) {
			guint r = s[0], g = s[1], b = s[2];
			guint a = (n_channels >= 4) ? s[3] : 255;
			if (a < 255) {
				r = (r * a + 127) / 255;
				g = (g * a + 127) / 255;
				b = (b * a + 127) / 255;
			}
			d[x] = (a << 24) | (r << 16) | (g << 8) | b;
			s += n_channels;
		}
	}

	cairo_surface_mark_dirty (surface);
	return surface;
}

static cairo_surface_t *
surface_from_encoded_bytes (const guchar *data, gsize len)
{
	GdkPixbufLoader *loader;
	GdkPixbuf *pixbuf;
	cairo_surface_t *surface = NULL;

	if (data == NULL || len == 0 || len > VTE_IMAGE_MAX_BYTES)
		return NULL;

	loader = gdk_pixbuf_loader_new ();
	if (gdk_pixbuf_loader_write (loader, data, len, NULL) &&
	    gdk_pixbuf_loader_close (loader, NULL)) {
		pixbuf = gdk_pixbuf_loader_get_pixbuf (loader);
		if (pixbuf != NULL)
			surface = surface_from_pixbuf (pixbuf);
	} else {
		gdk_pixbuf_loader_close (loader, NULL);
	}
	g_object_unref (loader);
	return surface;
}

static cairo_surface_t *
surface_from_raw_pixels (const guchar *data, gsize len, int w, int h, int bpp)
{
	cairo_surface_t *surface;
	guchar *dst;
	int dst_stride, x, y;
	gsize expected;

	if (data == NULL || w <= 0 || h <= 0 ||
	    w > VTE_IMAGE_MAX_DIM || h > VTE_IMAGE_MAX_DIM ||
	    (bpp != 3 && bpp != 4))
		return NULL;

	expected = (gsize) w * (gsize) h * (gsize) bpp;
	if (len < expected)
		return NULL;

	surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, w, h);
	if (cairo_surface_status (surface) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy (surface);
		return NULL;
	}

	dst = cairo_image_surface_get_data (surface);
	dst_stride = cairo_image_surface_get_stride (surface);

	for (y = 0; y < h; y++) {
		const guchar *s = data + (gsize) y * (gsize) w * (gsize) bpp;
		guint32 *d = (guint32 *) (dst + y * dst_stride);
		for (x = 0; x < w; x++) {
			guint r = s[0], g = s[1], b = s[2];
			guint a = (bpp == 4) ? s[3] : 255;
			if (a < 255) {
				r = (r * a + 127) / 255;
				g = (g * a + 127) / 255;
				b = (b * a + 127) / 255;
			}
			d[x] = (a << 24) | (r << 16) | (g << 8) | b;
			s += bpp;
		}
	}

	cairo_surface_mark_dirty (surface);
	return surface;
}

/* -------------------------------------------------------------------------
 * DEC Sixel Graphics Decoder
 * ------------------------------------------------------------------------- */

static guint32
hls_to_argb (int h, int l, int s)
{
	double hd, ld, sd, maxv, minv, r, g, b;

	/* VT340 HLS: H has 0=blue, 120=red, 240=green (offset +240 from standard HSL) */
	h = (h + 240) % 360;
	if (h < 0) h += 360;
	hd = h / 60.0;
	ld = CLAMP (l, 0, 100) / 100.0;
	sd = CLAMP (s, 0, 100) / 100.0;

	if (sd == 0.0) {
		r = g = b = ld;
	} else {
		double c = (1.0 - fabs (2.0 * ld - 1.0)) * sd;
		double x = c * (1.0 - fabs (fmod (hd, 2.0) - 1.0));
		minv = ld - c / 2.0;
		maxv = c;
		if (hd < 1.0)      { r = maxv; g = x;    b = 0.0;  }
		else if (hd < 2.0) { r = x;    g = maxv; b = 0.0;  }
		else if (hd < 3.0) { r = 0.0;  g = maxv; b = x;    }
		else if (hd < 4.0) { r = 0.0;  g = x;    b = maxv; }
		else if (hd < 5.0) { r = x;    g = 0.0;  b = maxv; }
		else               { r = maxv; g = 0.0;  b = x;    }
		r += minv;
		g += minv;
		b += minv;
	}

	return 0xff000000U |
	       ((guint32) CLAMP ((int) (r * 255.0 + 0.5), 0, 255) << 16) |
	       ((guint32) CLAMP ((int) (g * 255.0 + 0.5), 0, 255) << 8) |
	       (guint32) CLAMP ((int) (b * 255.0 + 0.5), 0, 255);
}

static void
sixel_init_palette (guint32 pal[256])
{
	static const guint32 vt340[16] = {
		0xff000000U, 0xff3333ccU, 0xffcc2121U, 0xff33cc33U,
		0xffcc33ccU, 0xff33ccccU, 0xffcccc33U, 0xff757575U,
		0xff424242U, 0xff545499U, 0xff994242U, 0xff549954U,
		0xff995499U, 0xff549999U, 0xff999954U, 0xffccccccU,
	};
	int i;
	for (i = 0; i < 16; i++)
		pal[i] = vt340[i];
	for (i = 16; i < 232; i++) {
		int idx = i - 16;
		int r = (idx / 36) * 51;
		int g = ((idx / 6) % 6) * 51;
		int b = (idx % 6) * 51;
		pal[i] = 0xff000000U | ((guint32) r << 16) | ((guint32) g << 8) | (guint32) b;
	}
	for (i = 232; i < 256; i++) {
		int v = 8 + (i - 232) * 10;
		pal[i] = 0xff000000U | ((guint32) v << 16) | ((guint32) v << 8) | (guint32) v;
	}
}

static int
sixel_parse_uint (const char **p, const char *end)
{
	int val = 0;
	while (*p < end && **p >= '0' && **p <= '9') {
		if (val < 100000)
			val = val * 10 + (**p - '0');
		(*p)++;
	}
	return val;
}

typedef struct {
	guint32 *pixels;
	int      cap_w;
	int      cap_h;
	int      used_w;
	int      used_h;
	guint32  bg_fill;
} SixelCanvas;

static gboolean
sixel_canvas_ensure (SixelCanvas *c, int need_w, int need_h)
{
	int new_w, new_h, y;
	guint32 *np;

	if (need_w <= c->cap_w && need_h <= c->cap_h)
		return TRUE;

	if (need_w > VTE_IMAGE_MAX_DIM)
		need_w = VTE_IMAGE_MAX_DIM;
	if (need_h > VTE_IMAGE_MAX_DIM)
		need_h = VTE_IMAGE_MAX_DIM;
	if (need_w <= c->cap_w && need_h <= c->cap_h)
		return TRUE;

	new_w = c->cap_w > 0 ? c->cap_w : 64;
	new_h = c->cap_h > 0 ? c->cap_h : 64;
	while (new_w < need_w)
		new_w = MIN (VTE_IMAGE_MAX_DIM, new_w * 2);
	while (new_h < need_h)
		new_h = MIN (VTE_IMAGE_MAX_DIM, new_h * 2);

	np = g_try_malloc_n ((gsize) new_w * (gsize) new_h, sizeof (guint32));
	if (np == NULL)
		return FALSE;

	if (c->bg_fill == 0) {
		memset (np, 0, (gsize) new_w * (gsize) new_h * sizeof (guint32));
	} else {
		gsize n = (gsize) new_w * (gsize) new_h;
		gsize i;
		for (i = 0; i < n; i++)
			np[i] = c->bg_fill;
	}

	if (c->pixels != NULL) {
		for (y = 0; y < c->cap_h; y++) {
			memcpy (np + (gsize) y * (gsize) new_w,
				c->pixels + (gsize) y * (gsize) c->cap_w,
				(gsize) c->cap_w * sizeof (guint32));
		}
		g_free (c->pixels);
	}

	c->pixels = np;
	c->cap_w = new_w;
	c->cap_h = new_h;
	return TRUE;
}

void
_vte_image_handle_sixel (VteTerminal *terminal, const char *payload, gsize len)
{
	const char *p = payload;
	const char *end = payload + len;
	int p_args[3] = { 0, 0, 0 };
	int p_idx = 0;
	guint32 palette[256];
	int cur_color = 0;
	int x = 0, y = 0;
	int raster_w = 0, raster_h = 0;
	SixelCanvas canvas = { NULL, 0, 0, 0, 0, 0 };
	cairo_surface_t *surface;
	int out_w, out_h, row;

	/* Parse DCS header parameters P1;P2;P3 up to 'q' */
	while (p < end && *p != 'q') {
		if (*p >= '0' && *p <= '9') {
			if (p_idx < 3)
				p_args[p_idx] = sixel_parse_uint (&p, end);
			else
				(void) sixel_parse_uint (&p, end);
		} else if (*p == ';') {
			p_idx++;
			p++;
		} else {
			p++;
		}
	}
	if (p >= end || *p != 'q')
		return;
	p++; /* skip 'q' */

	sixel_init_palette (palette);
	if (p_args[1] != 1) {
		/* Background fill requested (P2=0 or 2): use terminal default bg */
		PangoColor bg = terminal->pvt->palette[VTE_DEF_BG];
		canvas.bg_fill = 0xff000000U |
				 (((guint32) bg.red >> 8) << 16) |
				 (((guint32) bg.green >> 8) << 8) |
				 ((guint32) bg.blue >> 8);
	}

	while (p < end) {
		unsigned char ch = (unsigned char) *p++;
		if (ch == '"') {
			/* Raster attributes: "Pan;Pad;Ph;Pv */
			int vals[4] = { 0, 0, 0, 0 };
			int vi = 0;
			while (p < end && ((*p >= '0' && *p <= '9') || *p == ';')) {
				if (*p == ';') {
					vi++;
					p++;
				} else {
					int v = sixel_parse_uint (&p, end);
					if (vi < 4)
						vals[vi] = v;
				}
			}
			if (vals[2] > 0 && vals[3] > 0) {
				raster_w = MIN (vals[2], VTE_IMAGE_MAX_DIM);
				raster_h = MIN (vals[3], VTE_IMAGE_MAX_DIM);
				sixel_canvas_ensure (&canvas, raster_w, raster_h);
			}
		} else if (ch == '#') {
			int reg = sixel_parse_uint (&p, end) & 0xff;
			cur_color = reg;
			if (p < end && *p == ';') {
				int cspace = 0, c1 = 0, c2 = 0, c3 = 0;
				p++;
				cspace = sixel_parse_uint (&p, end);
				if (p < end && *p == ';') { p++; c1 = sixel_parse_uint (&p, end); }
				if (p < end && *p == ';') { p++; c2 = sixel_parse_uint (&p, end); }
				if (p < end && *p == ';') { p++; c3 = sixel_parse_uint (&p, end); }
				if (cspace == 1) {
					palette[reg] = hls_to_argb (c1, c2, c3);
				} else if (cspace == 2) {
					int r = CLAMP ((c1 * 255 + 50) / 100, 0, 255);
					int g = CLAMP ((c2 * 255 + 50) / 100, 0, 255);
					int b = CLAMP ((c3 * 255 + 50) / 100, 0, 255);
					palette[reg] = 0xff000000U |
						       ((guint32) r << 16) |
						       ((guint32) g << 8) |
						       (guint32) b;
				}
			}
		} else if (ch == '!') {
			int count = sixel_parse_uint (&p, end);
			if (count <= 0)
				count = 1;
			if (p < end && (unsigned char) *p >= 0x3f && (unsigned char) *p <= 0x7e) {
				unsigned int bits = (unsigned int) ((unsigned char) *p++ - 0x3f);
				int draw_count = MIN (count, VTE_IMAGE_MAX_DIM - x);
				if (draw_count > 0 && y < VTE_IMAGE_MAX_DIM) {
					if (sixel_canvas_ensure (&canvas, x + draw_count, y + 6)) {
						guint32 col = palette[cur_color];
						int bit, dx;
						for (bit = 0; bit < 6; bit++) {
							if ((bits & (1U << bit)) && (y + bit) < canvas.cap_h) {
								guint32 *dst = canvas.pixels + (gsize) (y + bit) * (gsize) canvas.cap_w + x;
								for (dx = 0; dx < draw_count; dx++)
									dst[dx] = col;
								if (y + bit + 1 > canvas.used_h)
									canvas.used_h = y + bit + 1;
							}
						}
						x += draw_count;
						if (x > canvas.used_w)
							canvas.used_w = x;
					}
				}
			}
		} else if (ch == '$') {
			x = 0;
		} else if (ch == '-') {
			x = 0;
			y += 6;
		} else if (ch >= 0x3f && ch <= 0x7e) {
			unsigned int bits = (unsigned int) (ch - 0x3f);
			if (x < VTE_IMAGE_MAX_DIM && y < VTE_IMAGE_MAX_DIM) {
				if (sixel_canvas_ensure (&canvas, x + 1, y + 6)) {
					guint32 col = palette[cur_color];
					int bit;
					for (bit = 0; bit < 6; bit++) {
						if ((bits & (1U << bit)) && (y + bit) < canvas.cap_h) {
							canvas.pixels[(gsize) (y + bit) * (gsize) canvas.cap_w + x] = col;
							if (y + bit + 1 > canvas.used_h)
								canvas.used_h = y + bit + 1;
						}
					}
					x++;
					if (x > canvas.used_w)
						canvas.used_w = x;
				}
			}
		}
	}

	out_w = MAX (canvas.used_w, raster_w);
	out_h = MAX (canvas.used_h, raster_h);
	if (canvas.pixels == NULL || out_w <= 0 || out_h <= 0) {
		g_free (canvas.pixels);
		return;
	}
	out_w = MIN (out_w, canvas.cap_w);
	out_h = MIN (out_h, canvas.cap_h);

	surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, out_w, out_h);
	if (cairo_surface_status (surface) == CAIRO_STATUS_SUCCESS) {
		guchar *dst = cairo_image_surface_get_data (surface);
		int dst_stride = cairo_image_surface_get_stride (surface);
		for (row = 0; row < out_h; row++) {
			memcpy (dst + (gsize) row * (gsize) dst_stride,
				canvas.pixels + (gsize) row * (gsize) canvas.cap_w,
				(gsize) out_w * sizeof (guint32));
		}
		cairo_surface_mark_dirty (surface);
		place_surface (terminal, surface, 0, 0, 0, TRUE);
	}
	cairo_surface_destroy (surface);
	g_free (canvas.pixels);
}

/* -------------------------------------------------------------------------
 * Kitty Graphics Protocol
 * ------------------------------------------------------------------------- */

static guchar *
decompress_zlib (const guchar *in, gsize in_len, gsize *out_len)
{
	GZlibDecompressor *decomp;
	GByteArray *out;
	guchar buf[16384];
	gsize in_pos = 0;
	GConverterResult res;

	decomp = g_zlib_decompressor_new (G_ZLIB_COMPRESSOR_FORMAT_ZLIB);
	out = g_byte_array_new ();

	for (;;) {
		gsize bytes_read = 0, bytes_written = 0;
		GError *err = NULL;
		res = g_converter_convert (G_CONVERTER (decomp),
					   in + in_pos, in_len - in_pos,
					   buf, sizeof (buf),
					   G_CONVERTER_INPUT_AT_END,
					   &bytes_read, &bytes_written, &err);
		if (bytes_written > 0) {
			if (out->len + bytes_written > VTE_IMAGE_MAX_BYTES) {
				g_clear_error (&err);
				g_object_unref (decomp);
				g_byte_array_unref (out);
				return NULL;
			}
			g_byte_array_append (out, buf, (guint) bytes_written);
		}
		in_pos += bytes_read;
		if (res == G_CONVERTER_FINISHED)
			break;
		if (res == G_CONVERTER_ERROR) {
			g_clear_error (&err);
			g_object_unref (decomp);
			g_byte_array_unref (out);
			return NULL;
		}
		if (bytes_read == 0 && bytes_written == 0)
			break;
	}

	g_object_unref (decomp);
	*out_len = out->len;
	return g_byte_array_free (out, FALSE);
}

static void
kitty_send_reply (VteTerminal *terminal, guint32 id, int quiet, const char *msg)
{
	char buf[128];
	gboolean is_ok = (strcmp (msg, "OK") == 0);

	/* A command without an image id gets no answer: the program is not waiting for one. */
	if (id == 0 || quiet >= 2 || (quiet == 1 && is_ok))
		return;
	g_snprintf (buf, sizeof (buf), "\e_Gi=%u;%s\e\\", id, msg);
	vte_terminal_feed_child (terminal, buf, -1);
}

static void
kitty_delete (VteTerminal *terminal, char d_mode, guint32 id)
{
	VteScreen *screen = terminal->pvt->screen;
	VteImageStore *store = terminal->pvt->image_store;
	guint i;

	if (d_mode == '\0' || d_mode == 'a' || d_mode == 'A') {
		_vte_screen_images_clear (terminal, screen);
		if (d_mode == 'A' && store != NULL) {
			g_hash_table_remove_all (store->cache);
			g_queue_clear (store->lru);
		}
		return;
	}
	if ((d_mode == 'i' || d_mode == 'I') && id != 0) {
		if (screen != NULL && screen->images != NULL) {
			for (i = 0; i < screen->images->strips->len; ) {
				VteImageStrip *strip = g_ptr_array_index (screen->images->strips, i);
				if (strip->image_id == id)
					g_ptr_array_remove_index_fast (screen->images->strips, i);
				else
					i++;
			}
			screen_images_update_max_row (screen->images);
		}
		if (store != NULL) {
			/* Deleting an image's placements takes its virtual placement along. */
			VteStoredImage *image = g_hash_table_lookup (store->cache, GUINT_TO_POINTER (id));
			if (image != NULL)
				image->virtual_cols = image->virtual_rows = 0;
		}
		if (d_mode == 'I' && store != NULL) {
			g_hash_table_remove (store->cache, GUINT_TO_POINTER (id));
			g_queue_remove (store->lru, GUINT_TO_POINTER (id));
		}
		_vte_invalidate_all (terminal);
		return;
	}
	if (d_mode == 'c' || d_mode == 'C') {
		glong crow = screen->cursor_current.row;
		glong ccol = screen->cursor_current.col;
		if (screen != NULL && screen->images != NULL) {
			for (i = 0; i < screen->images->strips->len; i++) {
				VteImageStrip *strip = g_ptr_array_index (screen->images->strips, i);
				if (crow == strip->row &&
				    ccol >= strip->col && ccol < strip->col + strip->cols) {
					screen_images_remove_placement (screen->images, strip->placement);
					break;
				}
			}
			_vte_invalidate_all (terminal);
		}
	}
}

void
_vte_image_handle_kitty (VteTerminal *terminal, const char *payload, gsize len)
{
	VteImageStore *store;
	const char *semi;
	const char *hdr_end;
	const char *p;
	char action = 'T';
	int format = 32;
	char medium = 'd';
	char compression = '\0';
	char delete_mode = '\0';
	int src_w = 0, src_h = 0, cols = 0, rows = 0;
	int more = 0, quiet = 0, no_move = 0, virtual = 0;
	guint32 id = 0;
	guchar *decoded = NULL;
	gsize decoded_len = 0;

	if (len == 0 || payload[0] != 'G')
		return;

	if (terminal->pvt->image_store == NULL)
		terminal->pvt->image_store = _vte_image_store_new ();
	store = terminal->pvt->image_store;

	p = payload + 1;
	semi = memchr (p, ';', len - 1);
	hdr_end = semi ? semi : (payload + len);

	while (p < hdr_end) {
		char key = *p++;
		const char *val_start;
		gsize val_len;
		if (p >= hdr_end || *p != '=')
			break;
		p++; /* skip '=' */
		val_start = p;
		while (p < hdr_end && *p != ',')
			p++;
		val_len = (gsize) (p - val_start);
		if (p < hdr_end && *p == ',')
			p++;

		if (val_len == 0)
			continue;
		switch (key) {
		case 'a': action = val_start[0]; break;
		case 'f': format = atoi (val_start); break;
		case 't': medium = val_start[0]; break;
		case 'o': compression = val_start[0]; break;
		case 'd': delete_mode = val_start[0]; break;
		case 's': src_w = atoi (val_start); break;
		case 'v': src_h = atoi (val_start); break;
		case 'c': cols = atoi (val_start); break;
		case 'r': rows = atoi (val_start); break;
		case 'm': more = atoi (val_start); break;
		case 'q': quiet = atoi (val_start); break;
		case 'C': no_move = atoi (val_start); break;
		case 'U': virtual = atoi (val_start); break;
		case 'i': id = (guint32) strtoul (val_start, NULL, 10); break;
		default: break;
		}
	}

	if (action == 'd') {
		kitty_delete (terminal, delete_mode, id);
		return;
	}

	if (action == 'q') {
		kitty_send_reply (terminal, id, quiet, "OK");
		return;
	}

	if (action == 'p') {
		VteStoredImage *cached = (id != 0)
			? g_hash_table_lookup (store->cache, GUINT_TO_POINTER (id))
			: NULL;
		if (cached != NULL) {
			if (virtual != 0)
				stored_image_set_virtual (terminal, cached, cols, rows);
			else
				place_surface (terminal, cached->surface, id, cols, rows, no_move == 0);
			kitty_send_reply (terminal, id, quiet, "OK");
		} else {
			kitty_send_reply (terminal, id, quiet, "ENOENT:image not found");
		}
		return;
	}

	/* Decode base64 payload if present */
	if (semi != NULL && (semi + 1) < (payload + len)) {
		gsize b64_len = (gsize) ((payload + len) - (semi + 1));
		char *b64_copy = g_strndup (semi + 1, b64_len);
		decoded = g_base64_decode (b64_copy, &decoded_len);
		g_free (b64_copy);
	}

	/* Handle multi-chunk transmission */
	if (store->chunk_active) {
		if (decoded != NULL && decoded_len > 0) {
			if (store->chunk_data->len + decoded_len <= VTE_IMAGE_MAX_BYTES)
				g_byte_array_append (store->chunk_data, decoded, (guint) decoded_len);
		}
		g_free (decoded);
		decoded = NULL;
		if (more != 0)
			return;
		/* Final chunk received: restore initial header params */
		action = store->chunk_action;
		format = store->chunk_format;
		medium = store->chunk_medium;
		compression = store->chunk_compression;
		src_w = store->chunk_src_w;
		src_h = store->chunk_src_h;
		cols = store->chunk_cols;
		rows = store->chunk_rows;
		quiet = store->chunk_quiet;
		no_move = store->chunk_no_move;
		virtual = store->chunk_virtual;
		id = store->chunk_id;
		decoded_len = store->chunk_data->len;
		decoded = g_byte_array_free (store->chunk_data, FALSE);
		store->chunk_data = NULL;
		store->chunk_active = FALSE;
	} else if (more != 0) {
		image_store_reset_chunk (store);
		store->chunk_active = TRUE;
		store->chunk_action = action;
		store->chunk_format = format;
		store->chunk_medium = medium;
		store->chunk_compression = compression;
		store->chunk_src_w = src_w;
		store->chunk_src_h = src_h;
		store->chunk_cols = cols;
		store->chunk_rows = rows;
		store->chunk_quiet = quiet;
		store->chunk_no_move = no_move;
		store->chunk_virtual = virtual;
		store->chunk_id = id;
		store->chunk_data = g_byte_array_new ();
		if (decoded != NULL && decoded_len > 0 && decoded_len <= VTE_IMAGE_MAX_BYTES)
			g_byte_array_append (store->chunk_data, decoded, (guint) decoded_len);
		g_free (decoded);
		return;
	}

	/* Load from file if medium is 'f' (file) or 't' (temp file) */
	if ((medium == 'f' || medium == 't') && decoded != NULL && decoded_len > 0) {
		char *filepath = g_strndup ((const char *) decoded, decoded_len);
		gchar *file_bytes = NULL;
		gsize file_len = 0;
		g_free (decoded);
		decoded = NULL;
		decoded_len = 0;
		if (g_file_get_contents (filepath, &file_bytes, &file_len, NULL)) {
			if (file_len <= VTE_IMAGE_MAX_BYTES) {
				decoded = (guchar *) file_bytes;
				decoded_len = file_len;
			} else {
				g_free (file_bytes);
			}
		}
		if (medium == 't' && strstr (filepath, "tty-graphics-protocol") != NULL)
			unlink (filepath);
		g_free (filepath);
	}

	/* Optional zlib decompression */
	if (compression == 'z' && decoded != NULL && decoded_len > 0) {
		gsize uncomp_len = 0;
		guchar *uncomp = decompress_zlib (decoded, decoded_len, &uncomp_len);
		g_free (decoded);
		decoded = uncomp;
		decoded_len = uncomp_len;
	}

	if (decoded == NULL || decoded_len == 0) {
		g_free (decoded);
		kitty_send_reply (terminal, id, quiet, "EINVAL:no image data");
		return;
	}

	{
		cairo_surface_t *surface = NULL;
		if (format == 100) {
			surface = surface_from_encoded_bytes (decoded, decoded_len);
		} else if (format == 32) {
			surface = surface_from_raw_pixels (decoded, decoded_len, src_w, src_h, 4);
		} else if (format == 24) {
			surface = surface_from_raw_pixels (decoded, decoded_len, src_w, src_h, 3);
		}
		g_free (decoded);

		if (surface == NULL) {
			kitty_send_reply (terminal, id, quiet, "EINVAL:failed to decode image");
			return;
		}

		if (id != 0)
			image_store_put (store, id, surface);

		if (action == 'T' || action == '\0') {
			VteStoredImage *stored = g_hash_table_lookup (store->cache, GUINT_TO_POINTER (id));
			/* A virtual placement shows nothing itself: placeholder cells show the image. */
			if (virtual == 0)
				place_surface (terminal, surface, id, cols, rows, no_move == 0);
			else if (id != 0 && stored != NULL)
				stored_image_set_virtual (terminal, stored, cols, rows);
		}

		cairo_surface_destroy (surface);
		kitty_send_reply (terminal, id, quiet, "OK");
	}
}

/* -------------------------------------------------------------------------
 * iTerm2 Inline Images (OSC 1337 ; File=...:<base64>)
 * ------------------------------------------------------------------------- */

static int
iterm2_parse_dim (const char *val, int cell_px, int screen_cells)
{
	char *endp = NULL;
	long n;

	if (val == NULL || val[0] == '\0' || strcmp (val, "auto") == 0)
		return 0;
	n = strtol (val, &endp, 10);
	if (n <= 0)
		return 0;
	if (endp != NULL && strcmp (endp, "px") == 0)
		return MAX (1, (int) ((n + cell_px - 1) / cell_px));
	if (endp != NULL && strcmp (endp, "%") == 0)
		return MAX (1, (int) ((screen_cells * n) / 100));
	return (int) n;
}

void
_vte_image_handle_iterm2 (VteTerminal *terminal, const char *payload, gsize len)
{
	const char *colon;
	char *params;
	char **parts;
	int i;
	gboolean is_inline = FALSE;
	int req_cols = 0, req_rows = 0;
	guchar *decoded;
	gsize decoded_len = 0;
	cairo_surface_t *surface;

	if (len < 6 || strncmp (payload, "File=", 5) != 0)
		return;

	colon = memchr (payload + 5, ':', len - 5);
	if (colon == NULL)
		return;

	params = g_strndup (payload + 5, (gsize) (colon - (payload + 5)));
	parts = g_strsplit (params, ";", -1);
	for (i = 0; parts != NULL && parts[i] != NULL; i++) {
		char *eq = strchr (parts[i], '=');
		if (eq == NULL)
			continue;
		*eq = '\0';
		if (strcmp (parts[i], "inline") == 0)
			is_inline = (atoi (eq + 1) != 0);
		else if (strcmp (parts[i], "width") == 0)
			req_cols = iterm2_parse_dim (eq + 1, MAX (1, terminal->char_width),
						     terminal->column_count);
		else if (strcmp (parts[i], "height") == 0)
			req_rows = iterm2_parse_dim (eq + 1, MAX (1, terminal->char_height),
						     terminal->row_count);
	}
	g_strfreev (parts);
	g_free (params);

	if (!is_inline)
		return;

	{
		gsize b64_len = (gsize) ((payload + len) - (colon + 1));
		char *b64_copy = g_strndup (colon + 1, b64_len);
		decoded = g_base64_decode (b64_copy, &decoded_len);
		g_free (b64_copy);
	}

	surface = surface_from_encoded_bytes (decoded, decoded_len);
	g_free (decoded);

	if (surface != NULL) {
		place_surface (terminal, surface, 0, req_cols, req_rows, TRUE);
		cairo_surface_destroy (surface);
	}
}
