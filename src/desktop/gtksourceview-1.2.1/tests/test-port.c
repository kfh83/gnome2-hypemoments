/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

#include <stdio.h>
#include <string.h>

#include <gtk/gtk.h>
#include <gtksourceview/gtksourceview.h>
#include <gtksourceview/gtksourcebuffer.h>
#include <gtksourceview/gtksourceiter.h>
#include <gtksourceview/gtksourcelanguage.h>
#include <gtksourceview/gtksourcelanguagesmanager.h>
#include <gtksourceview/gtksourcemarker.h>
#include <gtksourceview/gtksourceprintjob.h>
#include <gtksourceview/gtksourcestylescheme.h>
#include <gtksourceview/gtksourceview-typebuiltins.h>

static void
drain_events (void)
{
	while (gtk_events_pending ())
		gtk_main_iteration ();
}

static void
test_languages_and_highlighting (const char *specs_dir)
{
	GtkSourceLanguagesManager *lm;
	GSList *dirs, *langs;
	GtkSourceLanguage *c_lang;
	GtkSourceBuffer *buf;
	GtkWidget *win, *view;
	GtkTextIter start, end, match_start, match_end;
	GtkSourceMarker *m1, *m2;
	GSList *markers;
	char *text;

	/* Verify generated typebuiltins */
	g_assert (GTK_TYPE_SOURCE_SEARCH_FLAGS != G_TYPE_INVALID);
	g_assert (GTK_TYPE_SOURCE_TAG_STYLE_MASK != G_TYPE_INVALID);

	dirs = g_slist_append (NULL, (gpointer) specs_dir);
	lm = g_object_new (GTK_TYPE_SOURCE_LANGUAGES_MANAGER,
			   "lang_files_dirs", dirs,
			   NULL);
	g_slist_free (dirs);

	langs = (GSList *) gtk_source_languages_manager_get_available_languages (lm);
	g_assert (g_slist_length (langs) >= 30);

	c_lang = gtk_source_languages_manager_get_language_from_mime_type (lm, "text/x-csrc");
	g_assert (c_lang != NULL);
	g_assert (gtk_source_language_get_name (c_lang) != NULL);

	buf = gtk_source_buffer_new_with_language (c_lang);
	g_assert (gtk_source_buffer_get_check_brackets (buf) == TRUE);
	gtk_source_buffer_set_highlight (buf, TRUE);
	g_assert (gtk_source_buffer_get_highlight (buf) == TRUE);

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	view = gtk_source_view_new_with_buffer (buf);
	gtk_source_view_set_show_line_numbers (GTK_SOURCE_VIEW (view), TRUE);
	gtk_source_view_set_show_line_markers (GTK_SOURCE_VIEW (view), TRUE);
	gtk_source_view_set_highlight_current_line (GTK_SOURCE_VIEW (view), TRUE);
	gtk_container_add (GTK_CONTAINER (win), view);
	gtk_widget_show_all (win);
	drain_events ();

	/* Insert C code and verify highlighting & undo/redo */
	gtk_source_buffer_begin_not_undoable_action (buf);
	gtk_text_buffer_set_text (GTK_TEXT_BUFFER (buf),
		"/* block comment */\n"
		"int main(void) {\n"
		"    // line comment\n"
		"    const char *s = \"Hello World\";\n"
		"    return 0;\n"
		"}\n", -1);
	gtk_source_buffer_end_not_undoable_action (buf);
	g_assert (!gtk_source_buffer_can_undo (buf));

	/* User-undoable edit */
	gtk_text_buffer_get_end_iter (GTK_TEXT_BUFFER (buf), &end);
	gtk_text_buffer_insert (GTK_TEXT_BUFFER (buf), &end, "/* extra */\n", -1);
	drain_events ();
	g_assert (gtk_source_buffer_can_undo (buf));
	gtk_source_buffer_undo (buf);
	g_assert (gtk_source_buffer_can_redo (buf));
	gtk_source_buffer_redo (buf);
	gtk_source_buffer_undo (buf);

	/* Case-insensitive forward and backward search */
	gtk_text_buffer_get_start_iter (GTK_TEXT_BUFFER (buf), &start);
	g_assert (gtk_source_iter_forward_search (&start, "hello world",
						  GTK_SOURCE_SEARCH_CASE_INSENSITIVE,
						  &match_start, &match_end, NULL));
	text = gtk_text_buffer_get_text (GTK_TEXT_BUFFER (buf), &match_start, &match_end, FALSE);
	g_assert (strcmp (text, "Hello World") == 0);
	g_free (text);

	gtk_text_buffer_get_end_iter (GTK_TEXT_BUFFER (buf), &end);
	g_assert (gtk_source_iter_backward_search (&end, "BLOCK COMMENT",
						   GTK_SOURCE_SEARCH_CASE_INSENSITIVE,
						   &match_start, &match_end, NULL));

	/* Markers */
	gtk_text_buffer_get_iter_at_line (GTK_TEXT_BUFFER (buf), &start, 1);
	m1 = gtk_source_buffer_create_marker (buf, "m1", "bookmark", &start);
	g_assert (m1 != NULL);
	g_assert (strcmp (gtk_source_marker_get_name (m1), "m1") == 0);
	g_assert (gtk_source_marker_get_line (m1) == 1);

	gtk_text_buffer_get_iter_at_line (GTK_TEXT_BUFFER (buf), &end, 3);
	m2 = gtk_source_buffer_create_marker (buf, "m2", "bookmark", &end);
	g_assert (gtk_source_marker_next (m1) == m2);
	g_assert (gtk_source_marker_prev (m2) == m1);

	gtk_text_buffer_get_bounds (GTK_TEXT_BUFFER (buf), &start, &end);
	markers = gtk_source_buffer_get_markers_in_region (buf, &start, &end);
	g_assert (g_slist_length (markers) == 2);
	g_slist_free (markers);

	gtk_source_buffer_delete_marker (buf, m1);
	gtk_source_buffer_delete_marker (buf, m2);

	/* Print job construction & configuration */
	{
		GtkSourcePrintJob *pjob = gtk_source_print_job_new (NULL);
		gtk_source_print_job_set_buffer (pjob, buf);
		gtk_source_print_job_set_highlight (pjob, TRUE);
		gtk_source_print_job_set_print_numbers (pjob, 1);
		gtk_source_print_job_set_header_format (pjob, "test.c", NULL, "Page %N/%Q", TRUE);
		gtk_source_print_job_set_print_header (pjob, TRUE);
		g_assert (gtk_source_print_job_get_buffer (pjob) == buf);
		g_assert (gtk_source_print_job_get_highlight (pjob) == TRUE);
		g_object_unref (pjob);
	}

	gtk_widget_destroy (win);
	drain_events ();
	g_object_unref (buf);
	g_object_unref (lm);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_assert (argc >= 2);
	test_languages_and_highlighting (argv[1]);
	printf ("test-port: OK\n");
	return 0;
}
