#include <config.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <atk/atk.h>
#include <glade/glade.h>
#include <gtk/gtk.h>

#include "gtkhtml.h"
#include "htmlclue.h"
#include "htmlcluev.h"
#include "htmlcursor.h"
#include "htmlengine.h"
#include "htmlengine-edit.h"
#include "htmlengine-edit-tablecell.h"
#include "htmlengine-save.h"
#include "htmltable.h"
#include "htmltablecell.h"
#include "htmltext.h"
#include "htmltextslave.h"
#include "htmlundo.h"
#include "e-html-utils.h"

static void
load_editable (GtkHTML *html, const char *s)
{
	gtk_html_set_editable (html, FALSE);
	gtk_html_load_from_string (html, s, -1);
	gtk_html_set_editable (html, TRUE);
}

static void
test_paragraph_alignment (GtkHTML *html)
{
	load_editable (html, "<p>alignment test</p>");

	gtk_html_set_paragraph_alignment (html, GTK_HTML_PARAGRAPH_ALIGNMENT_CENTER);
	g_assert (gtk_html_get_paragraph_alignment (html) == GTK_HTML_PARAGRAPH_ALIGNMENT_CENTER);

	gtk_html_set_paragraph_alignment (html, GTK_HTML_PARAGRAPH_ALIGNMENT_RIGHT);
	g_assert (gtk_html_get_paragraph_alignment (html) == GTK_HTML_PARAGRAPH_ALIGNMENT_RIGHT);

	gtk_html_set_paragraph_alignment (html, GTK_HTML_PARAGRAPH_ALIGNMENT_LEFT);
	g_assert (gtk_html_get_paragraph_alignment (html) == GTK_HTML_PARAGRAPH_ALIGNMENT_LEFT);
}

static void
test_table_cell_valign_undo (GtkHTML *html)
{
	HTMLEngine *e = html->engine;
	HTMLTableCell *cell;

	load_editable (html, "<table><tr><td valign=\"top\">cell</td></tr></table>");
	html_cursor_jump_to_position (e->cursor, e, 2);
	cell = html_engine_get_table_cell (e);
	g_assert (cell != NULL);
	g_assert (HTML_CLUE (cell)->valign == HTML_VALIGN_TOP);

	html_engine_table_cell_set_valign (e, cell, HTML_VALIGN_BOTTOM);
	g_assert (HTML_CLUE (cell)->valign == HTML_VALIGN_BOTTOM);

	html_engine_undo (e);
	g_assert (HTML_CLUE (cell)->valign == HTML_VALIGN_TOP);
}

static void
test_save_buffer_and_dir (GtkHTML *html)
{
	HTMLEngineSaveState *state;
	const char *saved;

	load_editable (html, "<p>hello &amp; world</p>");
	HTML_CLUEV (html->engine->clue)->dir = HTML_DIRECTION_RTL;

	state = html_engine_save_buffer_new (html->engine, FALSE);
	g_assert (state != NULL);
	g_assert (html_engine_save (html->engine, state->receiver, state->user_data));

	saved = (const char *) html_engine_save_buffer_peek_text (state);
	g_assert (saved != NULL);
	g_assert (strstr (saved, "<BODY DIR=RTL") != NULL);
	g_assert (strstr (saved, "hello &amp; world") != NULL);

	html_engine_save_buffer_free (state);
}

static void
test_text_slave_glyph_items (GtkHTML *html)
{
	HTMLObject *flow, *obj;
	gboolean found_slave = FALSE;

	load_editable (html, "<p>long line of text with multiple words to exercise glyph items</p>");
	flow = HTML_CLUE (html->engine->clue)->head;
	g_assert (flow != NULL);
	for (obj = HTML_CLUE (flow)->head; obj != NULL; obj = obj->next) {
		if (HTML_IS_TEXT_SLAVE (obj)) {
			GSList *items = html_text_slave_get_glyph_items (HTML_TEXT_SLAVE (obj), html->engine->painter);
			g_assert (items != NULL);
			found_slave = TRUE;
		}
	}
	g_assert (found_slave);

	/* Reload to force destruction of the previous text slaves and their glyph_items */
	load_editable (html, "<p>replaced</p>");
}

static void
test_a11y (GtkHTML *html)
{
	AtkObject *acc;

	load_editable (html, "<p>accessible text</p>");
	acc = gtk_widget_get_accessible (GTK_WIDGET (html));
	g_assert (acc != NULL);
	g_assert (ATK_IS_OBJECT (acc));
	g_assert (atk_object_get_n_accessible_children (acc) >= 0);
}

static void
test_e_html_utils (void)
{
	char *res;

	res = e_text_to_html_full (
		"Visit https://example.com/a?b=1&c=2 or mail user@example.org.\n> quoted\n\xc3\xa9 \xff",
		E_TEXT_TO_HTML_CONVERT_NL | E_TEXT_TO_HTML_CONVERT_URLS |
		E_TEXT_TO_HTML_CONVERT_ADDRESSES | E_TEXT_TO_HTML_MARK_CITATION,
		0x336699);
	g_assert (res != NULL);
	g_assert (strstr (res, "href=\"https://example.com/a?b=1&amp;c=2\"") != NULL);
	g_assert (strstr (res, "href=\"mailto:user@example.org\"") != NULL);
	g_assert (strstr (res, "#336699") != NULL);
	g_free (res);
}

static void
test_editor_module_and_glade (const char *module_path, const char *glade_path)
{
	void *handle;
	void *sym;
	GladeXML *xml;
	GtkWidget *page;

	handle = dlopen (module_path, RTLD_NOW | RTLD_LOCAL);
	if (!handle)
		g_error ("dlopen(%s) failed: %s", module_path, dlerror ());
	sym = dlsym (handle, "Bonobo_Plugin_info");
	g_assert (sym != NULL);
	dlclose (handle);

	xml = glade_xml_new (glade_path, "image_page", GETTEXT_PACKAGE);
	g_assert (xml != NULL);
	page = glade_xml_get_widget (xml, "image_page");
	g_assert (GTK_IS_WIDGET (page));
	g_object_ref_sink (page);
	gtk_widget_destroy (page);
	g_object_unref (page);
	g_object_unref (xml);
}

int
main (int argc, char **argv)
{
	GtkWidget *win, *html_widget;
	GtkHTML *html;

	g_assert (argc >= 3);

	gtk_init (&argc, &argv);
	glade_init ();

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	html_widget = gtk_html_new ();
	html = GTK_HTML (html_widget);
	gtk_container_add (GTK_CONTAINER (win), html_widget);
	gtk_widget_show_all (win);

	test_paragraph_alignment (html);
	test_table_cell_valign_undo (html);
	test_save_buffer_and_dir (html);
	test_text_slave_glyph_items (html);
	test_a11y (html);
	test_e_html_utils ();
	test_editor_module_and_glade (argv[1], argv[2]);

	gtk_widget_destroy (win);
	return 0;
}
