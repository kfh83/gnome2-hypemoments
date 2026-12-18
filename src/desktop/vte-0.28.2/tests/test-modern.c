/*
 * Unit tests for vte-gnome2 modern terminal features:
 *  - 24-bit truecolor (semicolon and ISO 8613-6 colon subparameters)
 *  - Unknown OSC/CSI/OSC 8/OSC 133/OSC 9/Kitty keyboard clean swallowing
 *  - OSC 52 clipboard write (and write-only security)
 *  - Clipboard text/plain;charset=utf-8 MIME fallback (Firefox Copy buttons)
 *  - DECSCUSR cursor shapes & blink modes
 *  - DA1 Sixel capability advertisement
 *  - Unicode U+FE0F narrow symbol width & emoji handling
 *  - Sixel, Kitty Graphics Protocol (query/display/delete), and iTerm2 images
 *  - Legacy pseudo-transparency API preservation
 */

#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <gtk/gtk.h>
#include <vte/vte.h>

static void
pump_events (void)
{
	while (gtk_events_pending ())
		gtk_main_iteration_do (FALSE);
}

static GtkWidget *
create_terminal (GtkWidget **win_out)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *term = vte_terminal_new ();
	vte_terminal_set_size (VTE_TERMINAL (term), 80, 24);
	vte_terminal_set_encoding (VTE_TERMINAL (term), "UTF-8");
	gtk_container_add (GTK_CONTAINER (win), term);
	gtk_widget_show_all (win);
	pump_events ();
	*win_out = win;
	return term;
}

static gboolean
quit_loop_cb (gpointer data)
{
	gtk_main_quit ();
	return FALSE;
}

static void
wait_ms (guint ms)
{
	g_timeout_add_full (G_PRIORITY_LOW, ms, quit_loop_cb, NULL, NULL);
	gtk_main ();
}

static void
feed_and_pump (GtkWidget *term, const char *data, gssize len)
{
	vte_terminal_feed (VTE_TERMINAL (term), data, len);
	wait_ms (80);
}

static void
test_truecolor_semicolon_and_colon (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GArray *attrs = g_array_new (FALSE, TRUE, sizeof (VteCharAttributes));
	char *text;
	VteCharAttributes a0, a1;

	/* Semicolon 24-bit fg/bg on 'A', ISO 8613-6 colon 24-bit fg/bg on 'B' */
	feed_and_pump (term,
		"\033[38;2;18;52;86m\033[48;2;200;150;100mA"
		"\033[38:2::255:0:128m\033[48:2:10:20:30mB"
		"\033[0m",
		-1);

	text = vte_terminal_get_text_range (VTE_TERMINAL (term), 0, 0, 0, 10,
					    NULL, NULL, attrs);
	g_assert_nonnull (text);
	g_assert_true (g_str_has_prefix (text, "AB"));
	g_assert_cmpuint (attrs->len, >=, 2);

	a0 = g_array_index (attrs, VteCharAttributes, 0);
	g_assert_cmpuint (a0.fore.red,   ==, 0x1212);
	g_assert_cmpuint (a0.fore.green, ==, 0x3434);
	g_assert_cmpuint (a0.fore.blue,  ==, 0x5656);
	g_assert_cmpuint (a0.back.red,   ==, 0xc8c8);
	g_assert_cmpuint (a0.back.green, ==, 0x9696);
	g_assert_cmpuint (a0.back.blue,  ==, 0x6464);

	a1 = g_array_index (attrs, VteCharAttributes, 1);
	g_assert_cmpuint (a1.fore.red,   ==, 0xffff);
	g_assert_cmpuint (a1.fore.green, ==, 0x0000);
	g_assert_cmpuint (a1.fore.blue,  ==, 0x8080);
	g_assert_cmpuint (a1.back.red,   ==, 0x0a0a);
	g_assert_cmpuint (a1.back.green, ==, 0x1414);
	g_assert_cmpuint (a1.back.blue,  ==, 0x1e1e);

	g_free (text);
	g_array_free (attrs, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_escape_swallowing_and_underline_styles (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GArray *attrs = g_array_new (FALSE, TRUE, sizeof (VteCharAttributes));
	char *text;
	char *trimmed;

	feed_and_pump (term,
		"A"
		"\033]8;;https://example.com\033\\LINK\033]8;;\033\\"
		"B"
		"\033]133;A\007"
		"\033]9;4;1;50\007"
		"\033[>1u\033[?u\033[<u"
		"\033[?2026h"
		"\033[4:3m\033[58;2;255;0;0mC\033[4:0m\033[59m"
		"\033[?2026l",
		-1);

	text = vte_terminal_get_text_range (VTE_TERMINAL (term), 0, 0, 0, 40,
					    NULL, NULL, attrs);
	trimmed = g_strchomp (g_strdup (text));
	g_assert_cmpstr (trimmed, ==, "ALINKBC");
	g_assert_cmpuint (attrs->len, >=, 7);
	g_assert_true (g_array_index (attrs, VteCharAttributes, 6).underline != 0);

	g_free (trimmed);
	g_free (text);
	g_array_free (attrs, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_osc52_clipboard_write (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GtkClipboard *cb = gtk_clipboard_get (GDK_SELECTION_CLIPBOARD);
	char *got;

	gtk_clipboard_set_text (cb, "old", -1);
	pump_events ();

	/* OSC 52 write "hello world" (aGVsbG8gd29ybGQ=) */
	feed_and_pump (term, "\033]52;c;aGVsbG8gd29ybGQ=\007", -1);
	got = gtk_clipboard_wait_for_text (cb);
	g_assert_cmpstr (got, ==, "hello world");
	g_free (got);

	/* OSC 52 query ("?") must be ignored and must not clear clipboard */
	feed_and_pump (term, "\033]52;c;?\007", -1);
	got = gtk_clipboard_wait_for_text (cb);
	g_assert_cmpstr (got, ==, "hello world");
	g_free (got);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
mime_only_get_func (GtkClipboard     *clipboard,
		    GtkSelectionData *selection_data,
		    guint             info,
		    gpointer          user_data)
{
	const char *payload = user_data;
	gtk_selection_data_set (selection_data,
				gdk_atom_intern_static_string ("text/plain;charset=utf-8"),
				8,
				(const guchar *) payload,
				(gint) strlen (payload));
}

static void
mime_only_clear_func (GtkClipboard *clipboard, gpointer user_data)
{
}

static void
on_commit_collect (VteTerminal *term, gchar *text, guint size, gpointer user_data)
{
	GString *buf = user_data;
	g_string_append_len (buf, text, (gssize) size);
}

static void
test_clipboard_utf8_mime_fallback (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GtkClipboard *cb = gtk_clipboard_get (GDK_SELECTION_CLIPBOARD);
	GtkTargetEntry targets[] = {
		{ (gchar *) "text/plain;charset=utf-8", 0, 1 },
	};
	GString *received = g_string_new (NULL);
	int i;

	g_signal_connect (term, "commit", G_CALLBACK (on_commit_collect), received);

	g_assert_true (gtk_clipboard_set_with_data (cb, targets, 1,
						    mime_only_get_func,
						    mime_only_clear_func,
						    (gpointer) "firefox copy"));
	pump_events ();

	vte_terminal_paste_clipboard (VTE_TERMINAL (term));
	for (i = 0; i < 20 && received->len == 0; i++) {
		pump_events ();
		g_usleep (5000);
	}
	g_assert_cmpstr (received->str, ==, "firefox copy");

	g_string_free (received, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_decscusr_and_da1 (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GString *replies = g_string_new (NULL);

	g_signal_connect (term, "commit", G_CALLBACK (on_commit_collect), replies);

	feed_and_pump (term, "\033[5 q", -1);
	g_assert_cmpint (vte_terminal_get_cursor_shape (VTE_TERMINAL (term)), ==, VTE_CURSOR_SHAPE_IBEAM);
	g_assert_cmpint (vte_terminal_get_cursor_blink_mode (VTE_TERMINAL (term)), ==, VTE_CURSOR_BLINK_ON);

	feed_and_pump (term, "\033[4 q", -1);
	g_assert_cmpint (vte_terminal_get_cursor_shape (VTE_TERMINAL (term)), ==, VTE_CURSOR_SHAPE_UNDERLINE);
	g_assert_cmpint (vte_terminal_get_cursor_blink_mode (VTE_TERMINAL (term)), ==, VTE_CURSOR_BLINK_OFF);

	feed_and_pump (term, "\033[2 q", -1);
	g_assert_cmpint (vte_terminal_get_cursor_shape (VTE_TERMINAL (term)), ==, VTE_CURSOR_SHAPE_BLOCK);

	/* DA1 must advertise Sixel (4) and ANSI color (22) */
	feed_and_pump (term, "\033[c", -1);
	g_assert_cmpstr (replies->str, ==, "\033[?62;4;9;22c");

	/* XTVERSION (CSI > q) must reply DCS > | vte-gnome2 ... ST */
	g_string_truncate (replies, 0);
	feed_and_pump (term, "\033[>q", -1);
	g_assert_true (g_str_has_prefix (replies->str, "\033P>|vte-gnome2 "));
	g_assert_true (g_str_has_suffix (replies->str, "\033\\"));

	g_string_free (replies, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_unicode_fe0f_and_emoji (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	glong col = 0, row = 0;

	/* U+26A0 + U+FE0F + 'X': U+FE0F dropped on narrow cell -> cursor at col 2,
	 * and cell 0 contains U+26A0 alone (no U+FE0F appended). */
	feed_and_pump (term, "\xe2\x9a\xa0\xef\xb8\x8fX", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (col, ==, 2);
	{
		char *text = vte_terminal_get_text_range (VTE_TERMINAL (term),
							  0, 0, 0, 5,
							  NULL, NULL, NULL);
		char *trimmed = g_strchomp (g_strdup (text));
		g_assert_cmpstr (trimmed, ==, "\xe2\x9a\xa0X");
		g_free (trimmed);
		g_free (text);
	}

	/* Wide emoji U+1F680 (rocket) occupies 2 columns -> cursor at col 4 */
	feed_and_pump (term, "\xf0\x9f\x9a\x80", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (col, ==, 4);

	/* terminal-test.sh emoji row: |👍|👍🏽|🇬🇧|👨‍👩‍👧| must match |..|..|..|..| (13 cols) */
	feed_and_pump (term,
		"\r\n|\xf0\x9f\x91\x8d|\xf0\x9f\x91\x8d\xf0\x9f\x8f\xbd"
		"|\xf0\x9f\x87\xac\xf0\x9f\x87\xa7"
		"|\xf0\x9f\x91\xa8\xe2\x80\x8d\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x91\xa7|",
		-1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (col, ==, 13);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_images_sixel_kitty_iterm2 (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GString *replies = g_string_new (NULL);

	g_signal_connect (term, "commit", G_CALLBACK (on_commit_collect), replies);

	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 0);

	/* 1. Sixel: 12x6 solid red rectangle */
	feed_and_pump (term, "\033P0;1;0q\"1;1;12;6#1;2;100;0;0!12~\033\\", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	/* 2. Kitty query -> OK reply */
	feed_and_pump (term, "\033_Gi=42,a=q,s=1,v=1,f=24;AAAA\033\\", -1);
	g_assert_nonnull (strstr (replies->str, "\033_Gi=42;OK\033\\"));

	/* 3. Kitty direct 2x2 RGBA transmit & display */
	feed_and_pump (term, "\033_Gi=7,a=T,f=32,s=2,v=2;/////////////////////w==\033\\", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 2);

	/* 4. iTerm2 inline 1x1 PNG */
	feed_and_pump (term,
		"\033]1337;File=inline=1:iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+ip1sAAAAASUVORK5CYII=\007",
		-1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 3);

	/* 5. Kitty chunked transmission (m=1 then m=0) */
	feed_and_pump (term, "\033_Gi=8,a=T,f=32,s=2,v=2,m=1;////////////\033\\", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 3);
	feed_and_pump (term, "\033_Gm=0;/////////w==\033\\", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 4);

	/* 6. Kitty delete all clears images */
	feed_and_pump (term, "\033_Ga=d,d=a\033\\", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 0);

	/* 7. Legacy fake transparency API still intact */
	vte_terminal_set_background_transparent (VTE_TERMINAL (term), TRUE);
	vte_terminal_set_background_saturation (VTE_TERMINAL (term), 0.5);
	pump_events ();

	g_string_free (replies, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

/* A Kitty image that covers 4 columns and 2 rows from the cursor, which stays where it was. */
#define IMAGE_4X2 "\033_Ga=T,f=32,s=2,v=2,c=4,r=2,C=1;/////////////////////w==\033\\"

static void
test_image_erased_with_its_cells (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);

	feed_and_pump (term, "\033[H" IMAGE_4X2, -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	/* Erasing cells beside the image leaves it alone. */
	feed_and_pump (term, "\033[1;5H\033[K\033[3;1H\033[2K\033[J", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	/* Erasing one of its two rows leaves the other row. */
	feed_and_pump (term, "\033[1;1H\033[K", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	feed_and_pump (term, "\033[2;1H\033[4X", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 0);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_image_overwritten_by_text (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);

	feed_and_pump (term, "\033[H" IMAGE_4X2, -1);

	/* Text beside and below the image leaves it alone. */
	feed_and_pump (term, "\033[1;5Hbeside\033[3;1Hbelow", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	feed_and_pump (term, "\033[1;1Habcd", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	feed_and_pump (term, "\033[2;1Hab\033[2;3Hcd", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 0);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_image_scrolls_with_its_rows (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);

	feed_and_pump (term, "\033[5;1H" IMAGE_4X2, -1);

	/* Scrolling a region below the image leaves it alone. */
	feed_and_pump (term, "\033[10;20r\033[10;1H\033[11S", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	/* Three lines up inside a region moves the image from rows 5 and 6 to rows 2 and 3. */
	feed_and_pump (term, "\033[1;23r\033[3S\033[4;1H\033[J", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);
	feed_and_pump (term, "\033[2;1H\033[K", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	/* One more line leaves its last row on row 2, and the next line scrolls that row out of the region. */
	feed_and_pump (term, "\033[S", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);
	feed_and_pump (term, "\033[S\033[S", -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 0);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_image_replaced_by_image (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);

	feed_and_pump (term, "\033[H" IMAGE_4X2 "\033[H" IMAGE_4X2, -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	gtk_widget_destroy (win);
	pump_events ();
}

/* Reads the color drawn in the middle of the cell at the given column and row. */
static void
cell_color (GtkWidget *term, glong col, glong row, guchar rgb[3])
{
	GtkBorder *border = NULL;
	GdkPixbuf *pixbuf;
	gint x, y;

	gtk_widget_style_get (term, "inner-border", &border, NULL);
	x = (border != NULL ? border->left : 0) + (gint) (col * vte_terminal_get_char_width (VTE_TERMINAL (term))) +
	    (gint) vte_terminal_get_char_width (VTE_TERMINAL (term)) / 2;
	y = (border != NULL ? border->top : 0) + (gint) (row * vte_terminal_get_char_height (VTE_TERMINAL (term))) +
	    (gint) vte_terminal_get_char_height (VTE_TERMINAL (term)) / 2;
	gtk_border_free (border);

	gdk_window_process_updates (gtk_widget_get_window (term), TRUE);
	pixbuf = gdk_pixbuf_get_from_drawable (NULL, gtk_widget_get_window (term), NULL, x, y, 0, 0, 1, 1);
	g_assert_nonnull (pixbuf);
	memcpy (rgb, gdk_pixbuf_get_pixels (pixbuf), 3);
	g_object_unref (pixbuf);
}

/* Whether the middle of the cell at the given column and row is drawn in anything but black. */
static gboolean
cell_is_lit (GtkWidget *term, glong col, glong row)
{
	guchar rgb[3];

	cell_color (term, col, row, rgb);
	return rgb[0] != 0 || rgb[1] != 0 || rgb[2] != 0;
}

static void
test_image_painted_in_its_cells (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GdkColor black = { 0, 0, 0, 0 };

	vte_terminal_set_color_background (VTE_TERMINAL (term), &black);

	/* On a black background, the white image covers columns 0 to 3 of rows 0 and 1. */
	feed_and_pump (term, "\033[H" IMAGE_4X2 "\033[10;1H", -1);
	g_assert_true (cell_is_lit (term, 0, 0));
	g_assert_true (cell_is_lit (term, 3, 1));
	g_assert_false (cell_is_lit (term, 4, 0));
	g_assert_false (cell_is_lit (term, 0, 2));

	/* Erasing two cells of the first row uncovers those two only. */
	feed_and_pump (term, "\033[1;2H\033[2X\033[10;1H", -1);
	g_assert_true (cell_is_lit (term, 0, 0));
	g_assert_false (cell_is_lit (term, 1, 0));
	g_assert_false (cell_is_lit (term, 2, 0));
	g_assert_true (cell_is_lit (term, 3, 0));
	g_assert_true (cell_is_lit (term, 1, 1));

	/* Scrolled one line up, the second row of the image is drawn on the first row. */
	feed_and_pump (term, "\033[1;23r\033[S\033[10;1H", -1);
	g_assert_true (cell_is_lit (term, 1, 0));
	g_assert_false (cell_is_lit (term, 1, 1));

	gtk_widget_destroy (win);
	pump_events ();
}

#define MODEL_ROWS 24
#define MODEL_COLS 80

static void
model_clear (gboolean model[MODEL_ROWS][MODEL_COLS], gint row, gint start_col, gint end_col)
{
	gint col;

	for (col = MAX (start_col, 0); col < MIN (end_col, MODEL_COLS); col++)
		model[row][col] = FALSE;
}

/* Moves rows top to bottom by the given number of rows, down when it is positive, and blanks the rows that open up. */
static void
model_scroll (gboolean model[MODEL_ROWS][MODEL_COLS], gint top, gint bottom, gint by)
{
	gint row;

	for (row = (by < 0 ? top : bottom); row >= top && row <= bottom; row += (by < 0 ? 1 : -1)) {
		gint from = row - by;
		if (from >= top && from <= bottom)
			memcpy (model[row], model[from], sizeof (model[row]));
		else
			model_clear (model, row, 0, MODEL_COLS);
	}
}

/* Random erases, writes, scrolls and placements, compared cell by cell with a grid of flags. */
static void
test_image_cells_follow_a_model (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GdkColor black = { 0, 0, 0, 0 };
	gboolean model[MODEL_ROWS][MODEL_COLS];
	gint round, step, row, col, i;

	memset (model, 0, sizeof (model));
	vte_terminal_set_color_background (VTE_TERMINAL (term), &black);
	feed_and_pump (term, "\033[?25l", -1); /* the cursor would light its cell */

	for (round = 0; round < 40; round++) {
		GString *feed = g_string_new (NULL);

		for (step = 0; step < 8; step++) {
			gint r = g_test_rand_int_range (0, MODEL_ROWS);
			gint c = g_test_rand_int_range (0, MODEL_COLS);
			gint n = g_test_rand_int_range (1, 6);

			g_string_append_printf (feed, "\033[%d;%dH", r + 1, c + 1);
			switch (g_test_rand_int_range (0, 12)) {
			case 0:
			case 1:
			case 2: { /* an image n rows high and twice as wide */
				g_string_append_printf (feed, "\033_Ga=T,f=32,s=2,v=2,c=%d,r=%d,C=1;/////////////////////w==\033\\",
							2 * n, n);
				for (i = r; i < MIN (r + n, MODEL_ROWS); i++)
					for (col = c; col < MIN (c + 2 * n, MODEL_COLS); col++)
						model[i][col] = TRUE;
				break;
			}
			case 3: /* erase to the end of the line */
				g_string_append (feed, "\033[K");
				model_clear (model, r, c, MODEL_COLS);
				break;
			case 4: /* erase to the start of the line */
				g_string_append (feed, "\033[1K");
				model_clear (model, r, 0, c + 1);
				break;
			case 5: /* erase characters */
				g_string_append_printf (feed, "\033[%dX", n);
				model_clear (model, r, c, c + n);
				break;
			case 6: /* erase below */
				g_string_append (feed, "\033[J");
				model_clear (model, r, c, MODEL_COLS);
				for (i = r + 1; i < MODEL_ROWS; i++)
					model_clear (model, i, 0, MODEL_COLS);
				break;
			case 7: /* erase above */
				g_string_append (feed, "\033[1J");
				model_clear (model, r, 0, c + 1);
				for (i = 0; i < r; i++)
					model_clear (model, i, 0, MODEL_COLS);
				break;
			case 8: /* text, kept on the line */
				n = MIN (n, MODEL_COLS - c);
				g_string_append_len (feed, "      ", n);
				model_clear (model, r, c, c + n);
				break;
			case 9: { /* scroll a region of two or more rows up or down */
				gint top = MIN (r, MODEL_ROWS - 2);
				gint bottom = g_test_rand_int_range (top + 1, MODEL_ROWS);
				gboolean up = g_test_rand_bit ();
				g_string_append_printf (feed, "\033[%d;%dr\033[%d%c\033[r", top + 1, bottom + 1, n, up ? 'S' : 'T');
				model_scroll (model, top, bottom, up ? -n : n);
				break;
			}
			case 10: { /* insert or delete lines */
				gboolean insert = g_test_rand_bit ();
				g_string_append_printf (feed, "\033[%d%c", n, insert ? 'L' : 'M');
				model_scroll (model, r, MODEL_ROWS - 1, insert ? n : -n);
				break;
			}
			default: /* delete characters, which moves the rest of the line */
				g_string_append_printf (feed, "\033[%dP", n);
				model_clear (model, r, c, MODEL_COLS);
				break;
			}
		}
		feed_and_pump (term, feed->str, feed->len);
		g_string_free (feed, TRUE);

		for (row = 0; row < MODEL_ROWS; row++) {
			for (col = 0; col < MODEL_COLS; col++) {
				if (cell_is_lit (term, col, row) != model[row][col])
					g_error ("round %d: the cell at column %d, row %d %s an image",
						 round, col, row, model[row][col] ? "lost" : "shows");
			}
		}
	}

	gtk_widget_destroy (win);
	pump_events ();
}

/* A Sixel image far longer than one block of terminal input. */
static void
test_image_sixel_long (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GString *feed = g_string_new ("\033Pq\"1;1;100;1200#1;2;100;0;0#1");
	char *text;
	gint band;

	for (band = 0; band < 200; band++) {
		g_string_append_printf (feed, "%0100d-", 0);
		memset (feed->str + feed->len - 101, '~', 100);
	}
	g_string_append (feed, "\033\\");
	g_assert_cmpuint (feed->len, >, 20000);

	feed_and_pump (term, feed->str, feed->len);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);

	/* None of it was printed as text. */
	text = vte_terminal_get_text (VTE_TERMINAL (term), NULL, NULL, NULL);
	g_assert_null (strchr (text, '~'));
	g_free (text);

	g_string_free (feed, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

/* The Kitty protocol only answers commands that carry an image id. */
static void
test_image_kitty_reply_needs_id (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GString *replies = g_string_new (NULL);

	g_signal_connect (term, "commit", G_CALLBACK (on_commit_collect), replies);

	feed_and_pump (term, IMAGE_4X2, -1);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 1);
	g_assert_cmpstr (replies->str, ==, "");

	feed_and_pump (term, "\033_Gi=9,a=T,f=32,s=2,v=2;/////////////////////w==\033\\", -1);
	g_assert_cmpstr (replies->str, ==, "\033_Gi=9;OK\033\\");

	g_string_free (replies, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

/* Programs size images from the pixel size the pty reports. */
static void
test_pty_reports_pixel_size (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	VtePty *pty = vte_terminal_pty_new (VTE_TERMINAL (term), VTE_PTY_DEFAULT, NULL);
	PangoFontDescription *font;
	struct winsize size;

	g_assert_nonnull (pty);
	vte_terminal_set_pty_object (VTE_TERMINAL (term), pty);

	g_assert_cmpint (ioctl (vte_pty_get_fd (pty), TIOCGWINSZ, &size), ==, 0);
	g_assert_cmpint (size.ws_col, ==, 80);
	g_assert_cmpint (size.ws_xpixel, ==, 80 * vte_terminal_get_char_width (VTE_TERMINAL (term)));
	g_assert_cmpint (size.ws_ypixel, ==, 24 * vte_terminal_get_char_height (VTE_TERMINAL (term)));

	/* A new font changes the pixel size even when the rows and columns stay. */
	font = pango_font_description_from_string ("monospace 30");
	vte_terminal_set_font (VTE_TERMINAL (term), font);
	pango_font_description_free (font);
	pump_events ();
	g_assert_cmpint (ioctl (vte_pty_get_fd (pty), TIOCGWINSZ, &size), ==, 0);
	g_assert_cmpint (size.ws_xpixel, ==, size.ws_col * vte_terminal_get_char_width (VTE_TERMINAL (term)));
	g_assert_cmpint (size.ws_ypixel, ==, size.ws_row * vte_terminal_get_char_height (VTE_TERMINAL (term)));

	g_object_unref (pty);
	gtk_widget_destroy (win);
	pump_events ();
}

#define PLACEHOLDER "\xf4\x8e\xbb\xae" /* U+10EEEE */
#define MARK_0 "\xcc\x85"               /* U+0305, the diacritic for 0 */
#define MARK_1 "\xcc\x8d"               /* U+030D, the diacritic for 1 */

/* Stores image 5 for placeholders of 2 by 2 cells.  It is as large as those cells, so that each cell shows one
 * plain color: red and green above blue and white. */
static void
feed_quad_image (GtkWidget *term)
{
	gint cw = (gint) vte_terminal_get_char_width (VTE_TERMINAL (term));
	gint ch = (gint) vte_terminal_get_char_height (VTE_TERMINAL (term));
	static const guchar colors[2][2][3] = { { { 255, 0, 0 }, { 0, 255, 0 } }, { { 0, 0, 255 }, { 255, 255, 255 } } };
	guchar *pixels = g_malloc ((gsize) (2 * cw) * (gsize) (2 * ch) * 3);
	char *encoded, *command;
	gint x, y;

	for (y = 0; y < 2 * ch; y++)
		for (x = 0; x < 2 * cw; x++)
			memcpy (pixels + ((gsize) y * (gsize) (2 * cw) + (gsize) x) * 3, colors[y / ch][x / cw], 3);
	encoded = g_base64_encode (pixels, (gsize) (2 * cw) * (gsize) (2 * ch) * 3);
	command = g_strdup_printf ("\033_Ga=T,U=1,q=2,i=5,f=24,s=%d,v=%d,c=2,r=2;%s\033\\", 2 * cw, 2 * ch, encoded);
	feed_and_pump (term, command, -1);
	g_free (command);
	g_free (encoded);
	g_free (pixels);
}

static void
assert_cell_color (GtkWidget *term, glong col, glong row, guchar red, guchar green, guchar blue)
{
	guchar rgb[3];

	cell_color (term, col, row, rgb);
	g_assert_cmpuint (rgb[0], ==, red);
	g_assert_cmpuint (rgb[1], ==, green);
	g_assert_cmpuint (rgb[2], ==, blue);
}

static GtkWidget *
create_black_terminal (GtkWidget **win)
{
	GtkWidget *term = create_terminal (win);
	GdkColor black = { 0, 0, 0, 0 };

	vte_terminal_set_color_background (VTE_TERMINAL (term), &black);
	feed_and_pump (term, "\033[?25l", -1);
	return term;
}

static void
test_image_placeholder_cells (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_black_terminal (&win);

	/* The image alone shows nowhere. */
	feed_quad_image (term);
	g_assert_cmpuint (vte_terminal_get_image_count (VTE_TERMINAL (term)), ==, 0);
	g_assert_false (cell_is_lit (term, 0, 0));

	/* Each placeholder shows the part of the image its row and column marks name. */
	feed_and_pump (term,
		"\033[38;5;5m"
		"\033[1;1H" PLACEHOLDER MARK_0 MARK_0 PLACEHOLDER MARK_0 MARK_1
		"\033[2;1H" PLACEHOLDER MARK_1 MARK_0 PLACEHOLDER MARK_1 MARK_1
		"\033[5;10H" PLACEHOLDER MARK_1 MARK_0,
		-1);
	assert_cell_color (term, 0, 0, 255, 0, 0);
	assert_cell_color (term, 1, 0, 0, 255, 0);
	assert_cell_color (term, 0, 1, 0, 0, 255);
	assert_cell_color (term, 1, 1, 255, 255, 255);
	assert_cell_color (term, 9, 4, 0, 0, 255);
	g_assert_false (cell_is_lit (term, 2, 0));

	/* A placeholder for an image that does not exist shows nothing. */
	feed_and_pump (term, "\033[38;5;6m\033[8;1H" PLACEHOLDER MARK_0 MARK_0, -1);
	g_assert_false (cell_is_lit (term, 0, 7));

	/* Without its image a placeholder shows nothing. */
	feed_and_pump (term, "\033_Ga=d,d=I,i=5\033\\", -1);
	g_assert_false (cell_is_lit (term, 0, 0));
	g_assert_false (cell_is_lit (term, 9, 4));

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_image_placeholder_inherits (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_black_terminal (&win);

	feed_quad_image (term);
	feed_and_pump (term, "\033[38;5;5m", -1);

	/* With a row mark only, the column counts up from the placeholder on the left. */
	feed_and_pump (term, "\033[1;1H" PLACEHOLDER MARK_1 PLACEHOLDER MARK_1, -1);
	assert_cell_color (term, 0, 0, 0, 0, 255);
	assert_cell_color (term, 1, 0, 255, 255, 255);

	/* With no marks, the row is that of the placeholder on the left too. */
	feed_and_pump (term, "\033[3;1H" PLACEHOLDER MARK_1 PLACEHOLDER, -1);
	assert_cell_color (term, 1, 2, 255, 255, 255);
	feed_and_pump (term, "\033[5;1H" PLACEHOLDER PLACEHOLDER, -1);
	assert_cell_color (term, 0, 4, 255, 0, 0);
	assert_cell_color (term, 1, 4, 0, 255, 0);

	/* A placeholder of another image on the left passes nothing on. */
	feed_and_pump (term, "\033[7;1H\033[38;5;6m" PLACEHOLDER MARK_1 MARK_0 "\033[38;5;5m" PLACEHOLDER, -1);
	assert_cell_color (term, 1, 6, 255, 0, 0);

	gtk_widget_destroy (win);
	pump_events ();
}

/* A square image in a box 6 cells wide and 1 high keeps its shape in the middle of the box. */
static void
test_image_placeholder_keeps_aspect (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_black_terminal (&win);

	g_assert_cmpint (vte_terminal_get_char_height (VTE_TERMINAL (term)), <,
			 4 * vte_terminal_get_char_width (VTE_TERMINAL (term)));

	feed_and_pump (term,
		"\033_Ga=T,U=1,q=2,i=5,f=32,s=2,v=2,c=6,r=1;/////////////////////w==\033\\"
		"\033[38;5;5m\033[1;1H" PLACEHOLDER MARK_0
		PLACEHOLDER PLACEHOLDER PLACEHOLDER PLACEHOLDER PLACEHOLDER,
		-1);
	g_assert_false (cell_is_lit (term, 0, 0));
	g_assert_true (cell_is_lit (term, 2, 0));
	g_assert_true (cell_is_lit (term, 3, 0));
	g_assert_false (cell_is_lit (term, 5, 0));

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_focus_reporting_1004 (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GString *replies = g_string_new (NULL);
	GdkEventFocus ev;

	g_signal_connect (term, "commit", G_CALLBACK (on_commit_collect), replies);

	/* Enable DEC private mode 1004 (focus reporting) */
	feed_and_pump (term, "\033[?1004h", -1);

	memset (&ev, 0, sizeof (ev));
	ev.type = GDK_FOCUS_CHANGE;
	ev.window = gtk_widget_get_window (term);
	ev.send_event = TRUE;
	ev.in = TRUE;
	gtk_widget_event (term, (GdkEvent *) &ev);

	ev.in = FALSE;
	gtk_widget_event (term, (GdkEvent *) &ev);

	g_assert_cmpstr (replies->str, ==, "\033[I\033[O");

	/* Disable mode 1004 -> no further focus reports */
	g_string_truncate (replies, 0);
	feed_and_pump (term, "\033[?1004l", -1);
	ev.in = TRUE;
	gtk_widget_event (term, (GdkEvent *) &ev);
	g_assert_cmpstr (replies->str, ==, "");

	g_string_free (replies, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_osc8_hyperlinks_and_underline_styles (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	char *uri;

	/* OSC 8 hyperlink with SGR reset inside (SGR 0 must NOT end the link) */
	feed_and_pump (term,
		"X"
		"\033]8;;https://terminal.ninja/tools/terminal-test/\033\\"
		"\033[32mthe \033[0mmatrix"
		"\033]8;;\033\\"
		"Y\r\n"
		"\033[53moverline\033[55m "
		"\033[4:4m\033[58:2::255:0:0mdotted\033[0m "
		"\033[4:5m\033[58;2;0;255;0mdashed\033[0m",
		-1);

	/* Col 0 ('X') is not a link */
	uri = vte_terminal_hyperlink_check_at (VTE_TERMINAL (term), 0, 0);
	g_assert_null (uri);

	/* Col 1 ('t') and col 6 ('m', after SGR 0) both have the link URI */
	uri = vte_terminal_hyperlink_check_at (VTE_TERMINAL (term), 1, 0);
	g_assert_cmpstr (uri, ==, "https://terminal.ninja/tools/terminal-test/");
	g_free (uri);

	uri = vte_terminal_hyperlink_check_at (VTE_TERMINAL (term), 6, 0);
	g_assert_cmpstr (uri, ==, "https://terminal.ninja/tools/terminal-test/");
	g_free (uri);

	/* Col 11 ('Y') is after closing OSC 8 -> not a link */
	uri = vte_terminal_hyperlink_check_at (VTE_TERMINAL (term), 11, 0);
	g_assert_null (uri);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_nerd_font_glyphs (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	PangoContext *ctx;
	PangoLayout *layout;
	PangoFontDescription *desc;
	const char *icons = "\xee\x82\xa0\xee\x82\xb0\xef\x82\x9b\xee\x9c\xbc\xee\x9e\xa8\xef\x85\xb9";

	/* Realizing the VteTerminal loads SymbolsNerdFontMono-Regular.ttf */
	feed_and_pump (term, icons, -1);

	ctx = gtk_widget_get_pango_context (term);
	layout = pango_layout_new (ctx);
	desc = pango_font_description_from_string ("Monospace, Symbols Nerd Font Mono 10");
	pango_layout_set_font_description (layout, desc);
	pango_layout_set_text (layout, icons, -1);
	g_assert_cmpint (pango_layout_get_unknown_glyphs_count (layout), ==, 0);

	pango_font_description_free (desc);
	g_object_unref (layout);
	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_rep_cht_cbt_and_cursor_positioning (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	glong col = 0, row = 0;
	char *text;
	char *trimmed;

	/* REP (CSI Ps b): repeat preceding graphic character */
	feed_and_pump (term, "A\033[5bB", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 0);
	g_assert_cmpint (col, ==, 7);
	text = vte_terminal_get_text_range (VTE_TERMINAL (term), 0, 0, 0, 10, NULL, NULL, NULL);
	trimmed = g_strchomp (g_strdup (text));
	g_assert_cmpstr (trimmed, ==, "AAAAAAB");
	g_free (trimmed);
	g_free (text);

	/* CHT (CSI Ps I) and CBT (CSI Ps Z) with repeat counts */
	feed_and_pump (term, "\r\n\033[3IX", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 1);
	g_assert_cmpint (col, ==, 25);

	/* From col 25, back 2 tab stops -> col 24 (step 1), col 16 (step 2) */
	feed_and_pump (term, "\033[2ZY", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 1);
	g_assert_cmpint (col, ==, 17);

	/* DECST8C (CSI ? 5 W): clear all tab stops then reset to every 8 cols */
	feed_and_pump (term, "\033[3g\033[?5W\r\n\t", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 2);
	g_assert_cmpint (col, ==, 8);

	/* CUP / HVP with omitted row (CSI ;Ps H / CSI ;Ps f) must move to row 1, col Ps */
	feed_and_pump (term, "\033[5;5H\033[;12HZ", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 0);
	g_assert_cmpint (col, ==, 12);

	feed_and_pump (term, "\033[6;6H\033[;20fW", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 0);
	g_assert_cmpint (col, ==, 20);

	/* Bare VPA (CSI d) and HPA (CSI `) must default to row 1 / col 1 */
	feed_and_pump (term, "\033[6;9H\033[d", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 0);
	g_assert_cmpint (col, ==, 8);

	feed_and_pump (term, "\033[`", -1);
	vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
	g_assert_cmpint (row, ==, 0);
	g_assert_cmpint (col, ==, 0);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_ech_el_and_wide_char_cleanup (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GArray *attrs = g_array_new (FALSE, TRUE, sizeof (VteCharAttributes));
	char *text;
	int i;

	/* ECH (CSI 5 X) with a 24-bit background must fill ALL 5 erased cells
	 * including the last cell (off-by-one regression check). Write 'Z' at
	 * col 8 (1-based) so get_text_range includes all 5 erased cells. */
	feed_and_pump (term, "AB\033[48;2;200;100;50m\033[5X\033[0m\033[8GZ", -1);
	text = vte_terminal_get_text_range (VTE_TERMINAL (term), 0, 0, 0, 10, NULL, NULL, attrs);
	g_assert_nonnull (text);
	g_assert_cmpuint (attrs->len, >=, 8);
	for (i = 2; i < 7; i++) {
		VteCharAttributes a = g_array_index (attrs, VteCharAttributes, i);
		g_assert_cmpuint (a.back.red,   ==, 0xc8c8);
		g_assert_cmpuint (a.back.green, ==, 0x6464);
		g_assert_cmpuint (a.back.blue,  ==, 0x3232);
	}
	g_assert_cmpint (text[7], ==, 'Z');
	g_free (text);
	g_array_free (attrs, TRUE);

	/* Wide character overwritten at col 0 by a narrow char must cleanly replace it */
	feed_and_pump (term, "\033[2;1H\xf0\x9f\x9a\x80Z\033[2;1HA", -1);
	text = vte_terminal_get_text_range (VTE_TERMINAL (term), 1, 0, 1, 5, NULL, NULL, NULL);
	g_assert_nonnull (text);
	g_assert_cmpint (text[0], ==, 'A');
	g_assert_cmpint (text[2], ==, 'Z');
	g_free (text);

	gtk_widget_destroy (win);
	pump_events ();
}

static void
test_decrqm_osc10_11_and_sync_output (void)
{
	GtkWidget *win = NULL;
	GtkWidget *term = create_terminal (&win);
	GString *replies = g_string_new (NULL);
	char *text;
	char *trimmed;

	g_signal_connect (term, "commit", G_CALLBACK (on_commit_collect), replies);

	/* DECRQM: mode 2026 initially reset (2), mode 2027 unrecognized (0) */
	feed_and_pump (term, "\033[?2026$p\033[?2027$p", -1);
	g_assert_nonnull (strstr (replies->str, "\033[?2026;2$y"));
	g_assert_nonnull (strstr (replies->str, "\033[?2027;0$y"));

	/* Enable 2026, query again (1=set), clear screen inside sync block, then disable 2026 */
	g_string_truncate (replies, 0);
	feed_and_pump (term, "\033[?2026h\033[?2026$p\033[2J\033[HSYNC_OK\033[?2026l", -1);
	g_assert_nonnull (strstr (replies->str, "\033[?2026;1$y"));
	{
		glong col = 0, row = 0;
		vte_terminal_get_cursor_position (VTE_TERMINAL (term), &col, &row);
		g_assert_cmpint (col, ==, 7);
		text = vte_terminal_get_text_range (VTE_TERMINAL (term), row, 0, row, 15, NULL, NULL, NULL);
		trimmed = g_strchomp (g_strdup (text));
		g_assert_cmpstr (trimmed, ==, "SYNC_OK");
		g_free (trimmed);
		g_free (text);
	}

	/* OSC 10;? and OSC 11;? must reply with rgb:RRRR/GGGG/BBBB */
	g_string_truncate (replies, 0);
	feed_and_pump (term, "\033]10;?\007\033]11;?\007", -1);
	g_assert_nonnull (strstr (replies->str, "\033]10;rgb:"));
	g_assert_nonnull (strstr (replies->str, "\033]11;rgb:"));

	g_string_free (replies, TRUE);
	gtk_widget_destroy (win);
	pump_events ();
}

int
main (int argc, char **argv)
{
	gtk_test_init (&argc, &argv, NULL);

	g_test_add_func ("/vte/truecolor", test_truecolor_semicolon_and_colon);
	g_test_add_func ("/vte/escapes", test_escape_swallowing_and_underline_styles);
	g_test_add_func ("/vte/osc52", test_osc52_clipboard_write);
	g_test_add_func ("/vte/clipboard-mime-fallback", test_clipboard_utf8_mime_fallback);
	g_test_add_func ("/vte/decscusr-da1", test_decscusr_and_da1);
	g_test_add_func ("/vte/unicode-fe0f-emoji", test_unicode_fe0f_and_emoji);
	g_test_add_func ("/vte/images", test_images_sixel_kitty_iterm2);
	g_test_add_func ("/vte/image-erased-with-its-cells", test_image_erased_with_its_cells);
	g_test_add_func ("/vte/image-overwritten-by-text", test_image_overwritten_by_text);
	g_test_add_func ("/vte/image-scrolls-with-its-rows", test_image_scrolls_with_its_rows);
	g_test_add_func ("/vte/image-replaced-by-image", test_image_replaced_by_image);
	g_test_add_func ("/vte/image-painted-in-its-cells", test_image_painted_in_its_cells);
	g_test_add_func ("/vte/image-cells-follow-a-model", test_image_cells_follow_a_model);
	g_test_add_func ("/vte/image-sixel-long", test_image_sixel_long);
	g_test_add_func ("/vte/image-kitty-reply-needs-id", test_image_kitty_reply_needs_id);
	g_test_add_func ("/vte/pty-reports-pixel-size", test_pty_reports_pixel_size);
	g_test_add_func ("/vte/image-placeholder-cells", test_image_placeholder_cells);
	g_test_add_func ("/vte/image-placeholder-inherits", test_image_placeholder_inherits);
	g_test_add_func ("/vte/image-placeholder-keeps-aspect", test_image_placeholder_keeps_aspect);
	g_test_add_func ("/vte/focus-1004", test_focus_reporting_1004);
	g_test_add_func ("/vte/osc8-hyperlinks", test_osc8_hyperlinks_and_underline_styles);
	g_test_add_func ("/vte/nerd-font-glyphs", test_nerd_font_glyphs);
	g_test_add_func ("/vte/rep-cht-cbt-cursor", test_rep_cht_cbt_and_cursor_positioning);
	g_test_add_func ("/vte/ech-el-wide-cleanup", test_ech_el_and_wide_char_cleanup);
	g_test_add_func ("/vte/decrqm-osc10-11-sync", test_decrqm_osc10_11_and_sync_output);

	return g_test_run ();
}
