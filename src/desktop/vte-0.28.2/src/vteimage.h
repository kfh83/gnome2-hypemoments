/*
 * vteimage.h - In-terminal image rendering (Sixel, Kitty, iTerm2) for vte-gnome2.
 *
 * This library is free software; you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License as published by the Free
 * Software Foundation; either version 2.1 of the License, or (at your option)
 * any later version.
 */

#ifndef vte_vteimage_h_included
#define vte_vteimage_h_included

#include <glib.h>
#include <gdk/gdk.h>
#include <cairo.h>
#include "vte.h"

G_BEGIN_DECLS

typedef struct _VteImageStore VteImageStore;
typedef struct _VteScreenImages VteScreenImages;

void _vte_screen_images_clear  (VteTerminal *terminal, gpointer screen_ptr);
void _vte_screen_images_prune  (gpointer screen_ptr, glong min_row);
void _vte_screen_images_paint  (VteTerminal *terminal, gpointer screen_ptr,
				const GdkRectangle *area);
guint _vte_screen_images_count (gpointer screen_ptr);
void _vte_screen_images_erase_cells  (VteTerminal *terminal, gpointer screen_ptr,
				      glong row, glong start_col, glong end_col);
void _vte_screen_images_row_inserted (gpointer screen_ptr, glong position);
void _vte_screen_images_row_removed  (gpointer screen_ptr, glong position);
void _vte_screen_images_free         (VteScreenImages *images);

VteImageStore *_vte_image_store_new  (void);
void           _vte_image_store_free (VteImageStore *store);

void _vte_image_handle_sixel  (VteTerminal *terminal, const char *payload, gsize len);
void _vte_image_handle_kitty  (VteTerminal *terminal, const char *payload, gsize len);
void _vte_image_handle_iterm2 (VteTerminal *terminal, const char *payload, gsize len);

G_END_DECLS

#endif /* vte_vteimage_h_included */
