/*
 * vteplaceholder.c - Images shown through Unicode placeholder cells of the Kitty graphics protocol.
 *
 * This library is free software; you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License as published by the Free
 * Software Foundation; either version 2.1 of the License, or (at your option)
 * any later version.
 */

#include <config.h>

#include <stdlib.h>

#include "vteimage.h"
#include "vte-private.h"
#include "vtedraw.h"

/* The combining characters that stand for the numbers 0, 1, 2 and so on, in that order.  They are the ones the Kitty
 * graphics protocol lists in rowcolumn-diacritics.txt. */
static const gunichar number_marks[] = {
	0x0305, 0x030D, 0x030E, 0x0310, 0x0312, 0x033D, 0x033E, 0x033F,
	0x0346, 0x034A, 0x034B, 0x034C, 0x0350, 0x0351, 0x0352, 0x0357,
	0x035B, 0x0363, 0x0364, 0x0365, 0x0366, 0x0367, 0x0368, 0x0369,
	0x036A, 0x036B, 0x036C, 0x036D, 0x036E, 0x036F, 0x0483, 0x0484,
	0x0485, 0x0486, 0x0487, 0x0592, 0x0593, 0x0594, 0x0595, 0x0597,
	0x0598, 0x0599, 0x059C, 0x059D, 0x059E, 0x059F, 0x05A0, 0x05A1,
	0x05A8, 0x05A9, 0x05AB, 0x05AC, 0x05AF, 0x05C4, 0x0610, 0x0611,
	0x0612, 0x0613, 0x0614, 0x0615, 0x0616, 0x0617, 0x0657, 0x0658,
	0x0659, 0x065A, 0x065B, 0x065D, 0x065E, 0x06D6, 0x06D7, 0x06D8,
	0x06D9, 0x06DA, 0x06DB, 0x06DC, 0x06DF, 0x06E0, 0x06E1, 0x06E2,
	0x06E4, 0x06E7, 0x06E8, 0x06EB, 0x06EC, 0x0730, 0x0732, 0x0733,
	0x0735, 0x0736, 0x073A, 0x073D, 0x073F, 0x0740, 0x0741, 0x0743,
	0x0745, 0x0747, 0x0749, 0x074A, 0x07EB, 0x07EC, 0x07ED, 0x07EE,
	0x07EF, 0x07F0, 0x07F1, 0x07F3, 0x0816, 0x0817, 0x0818, 0x0819,
	0x081B, 0x081C, 0x081D, 0x081E, 0x081F, 0x0820, 0x0821, 0x0822,
	0x0823, 0x0825, 0x0826, 0x0827, 0x0829, 0x082A, 0x082B, 0x082C,
	0x082D, 0x0951, 0x0953, 0x0954, 0x0F82, 0x0F83, 0x0F86, 0x0F87,
	0x135D, 0x135E, 0x135F, 0x17DD, 0x193A, 0x1A17, 0x1A75, 0x1A76,
	0x1A77, 0x1A78, 0x1A79, 0x1A7A, 0x1A7B, 0x1A7C, 0x1B6B, 0x1B6D,
	0x1B6E, 0x1B6F, 0x1B70, 0x1B71, 0x1B72, 0x1B73, 0x1CD0, 0x1CD1,
	0x1CD2, 0x1CDA, 0x1CDB, 0x1CE0, 0x1DC0, 0x1DC1, 0x1DC3, 0x1DC4,
	0x1DC5, 0x1DC6, 0x1DC7, 0x1DC8, 0x1DC9, 0x1DCB, 0x1DCC, 0x1DD1,
	0x1DD2, 0x1DD3, 0x1DD4, 0x1DD5, 0x1DD6, 0x1DD7, 0x1DD8, 0x1DD9,
	0x1DDA, 0x1DDB, 0x1DDC, 0x1DDD, 0x1DDE, 0x1DDF, 0x1DE0, 0x1DE1,
	0x1DE2, 0x1DE3, 0x1DE4, 0x1DE5, 0x1DE6, 0x1DFE, 0x20D0, 0x20D1,
	0x20D4, 0x20D5, 0x20D6, 0x20D7, 0x20DB, 0x20DC, 0x20E1, 0x20E7,
	0x20E9, 0x20F0, 0x2CEF, 0x2CF0, 0x2CF1, 0x2DE0, 0x2DE1, 0x2DE2,
	0x2DE3, 0x2DE4, 0x2DE5, 0x2DE6, 0x2DE7, 0x2DE8, 0x2DE9, 0x2DEA,
	0x2DEB, 0x2DEC, 0x2DED, 0x2DEE, 0x2DEF, 0x2DF0, 0x2DF1, 0x2DF2,
	0x2DF3, 0x2DF4, 0x2DF5, 0x2DF6, 0x2DF7, 0x2DF8, 0x2DF9, 0x2DFA,
	0x2DFB, 0x2DFC, 0x2DFD, 0x2DFE, 0x2DFF, 0xA66F, 0xA67C, 0xA67D,
	0xA6F0, 0xA6F1, 0xA8E0, 0xA8E1, 0xA8E2, 0xA8E3, 0xA8E4, 0xA8E5,
	0xA8E6, 0xA8E7, 0xA8E8, 0xA8E9, 0xA8EA, 0xA8EB, 0xA8EC, 0xA8ED,
	0xA8EE, 0xA8EF, 0xA8F0, 0xA8F1, 0xAAB0, 0xAAB2, 0xAAB3, 0xAAB7,
	0xAAB8, 0xAABE, 0xAABF, 0xAAC1, 0xFE20, 0xFE21, 0xFE22, 0xFE23,
	0xFE24, 0xFE25, 0xFE26, 0x10A0F, 0x10A38, 0x1D185, 0x1D186, 0x1D187,
	0x1D188, 0x1D189, 0x1D1AA, 0x1D1AB, 0x1D1AC, 0x1D1AD, 0x1D242, 0x1D243,
	0x1D244,
};

static int
compare_unichars (const void *a, const void *b)
{
	gunichar left = *(const gunichar *) a;
	gunichar right = *(const gunichar *) b;

	return (left > right) - (left < right);
}

/* Returns the number a combining character stands for, or -1 when it stands for none. */
static gint
mark_number (gunichar mark)
{
	const gunichar *found = bsearch (&mark, number_marks, G_N_ELEMENTS (number_marks),
					 sizeof (number_marks[0]), compare_unichars);

	return found != NULL ? (gint) (found - number_marks) : -1;
}

/* Returns the id of the image a placeholder with this foreground color shows, or 0 when the color names none. */
static guint32
image_id_from_color (guint fore)
{
	if (VTE_COLOR_IS_DIRECT (fore))
		return fore & 0xffffffU;
	return fore < 256 ? fore : 0;
}

/* Reads the row and column marks of a placeholder cell.  A mark that is missing leaves its value at -1. */
static void
read_marks (vteunistr c, GString *scratch, gint *image_row, gint *image_col)
{
	const char *p;

	*image_row = *image_col = -1;

	g_string_truncate (scratch, 0);
	_vte_unistr_append_to_string (c, scratch);

	p = g_utf8_next_char (scratch->str); /* past the placeholder character */
	if (*p == '\0')
		return;
	*image_row = mark_number (g_utf8_get_char (p));
	if (*image_row < 0)
		return;

	p = g_utf8_next_char (p);
	if (*p != '\0')
		*image_col = mark_number (g_utf8_get_char (p));
}

/* Draws, over each placeholder cell in the area, the part of its image that the cell stands for. */
void
_vte_screen_placeholders_paint (VteTerminal *terminal, gpointer screen_ptr, const GdkRectangle *area)
{
	VteScreen *screen = screen_ptr;
	VteImageStore *store = terminal->pvt->image_store;
	GString *scratch = NULL;
	glong row, first_row, last_row;
	gint cw, ch, left, top;

	if (!_vte_image_store_has_images (store))
		return;

	cw = MAX (1, terminal->char_width);
	ch = MAX (1, terminal->char_height);
	left = terminal->pvt->inner_border.left;
	top = terminal->pvt->inner_border.top;

	first_row = screen->scroll_delta + MAX (0, area->y - top) / ch;
	last_row = screen->scroll_delta + MAX (0, area->y + area->height - 1 - top) / ch;

	for (row = first_row; row <= last_row; row++) {
		const VteRowData *row_data;
		/* The placeholder in the cell to the left, which passes on what a cell leaves out. */
		gboolean have_left = FALSE;
		guint left_fore = 0;
		gint left_image_row = 0, left_image_col = 0;
		glong col, length;

		if (!_vte_ring_contains (screen->row_data, row))
			continue;
		row_data = _vte_ring_index (screen->row_data, row);
		length = _vte_row_data_length (row_data);

		for (col = 0; col < length; col++) {
			const VteCell *cell = _vte_row_data_get (row_data, col);
			cairo_surface_t *surface;
			GdkRectangle cell_area;
			gint image_row, image_col, box_cols, box_rows;
			gint surface_w, surface_h, box_w, box_h, w, h;
			double scale;

			if (!_vte_image_is_placeholder (cell->c)) {
				have_left = FALSE;
				continue;
			}

			if (scratch == NULL)
				scratch = g_string_new (NULL);
			read_marks (cell->c, scratch, &image_row, &image_col);

			if (image_col < 0) {
				gboolean continues = have_left && left_fore == cell->attr.fore &&
						     (image_row < 0 || image_row == left_image_row);
				if (image_row < 0)
					image_row = continues ? left_image_row : 0;
				image_col = continues ? left_image_col + 1 : 0;
			}
			have_left = TRUE;
			left_fore = cell->attr.fore;
			left_image_row = image_row;
			left_image_col = image_col;

			cell_area.x = left + (gint) (col * cw);
			cell_area.y = top + (gint) ((row - screen->scroll_delta) * ch);
			cell_area.width = cw;
			cell_area.height = ch;
			if (cell_area.x + cell_area.width <= area->x || cell_area.x >= area->x + area->width)
				continue;

			if (!_vte_image_store_get_virtual (store, image_id_from_color (cell->attr.fore),
							   &surface, &box_cols, &box_rows))
				continue;

			/* The image keeps its shape and sits in the middle of its box of cells. */
			surface_w = cairo_image_surface_get_width (surface);
			surface_h = cairo_image_surface_get_height (surface);
			box_w = box_cols * cw;
			box_h = box_rows * ch;
			scale = MIN ((double) box_w / (double) surface_w, (double) box_h / (double) surface_h);
			w = MAX (1, (gint) ((double) surface_w * scale + 0.5));
			h = MAX (1, (gint) ((double) surface_h * scale + 0.5));

			_vte_draw_surface (terminal->pvt->draw, surface,
					   cell_area.x - image_col * cw + (box_w - w) / 2,
					   cell_area.y - image_row * ch + (box_h - h) / 2,
					   w, h, &cell_area);
		}
	}

	if (scratch != NULL)
		g_string_free (scratch, TRUE);
}
