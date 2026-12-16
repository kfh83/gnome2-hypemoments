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
	g_test_add_func ("/vte/focus-1004", test_focus_reporting_1004);
	g_test_add_func ("/vte/osc8-hyperlinks", test_osc8_hyperlinks_and_underline_styles);
	g_test_add_func ("/vte/nerd-font-glyphs", test_nerd_font_glyphs);
	g_test_add_func ("/vte/rep-cht-cbt-cursor", test_rep_cht_cbt_and_cursor_positioning);
	g_test_add_func ("/vte/ech-el-wide-cleanup", test_ech_el_and_wide_char_cleanup);
	g_test_add_func ("/vte/decrqm-osc10-11-sync", test_decrqm_osc10_11_and_sync_output);

	return g_test_run ();
}
