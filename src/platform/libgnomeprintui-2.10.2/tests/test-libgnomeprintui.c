#include <config.h>

#include <string.h>

#include <gtk/gtk.h>
#include <libgnomeprint/gnome-print.h>
#include <libgnomeprint/gnome-print-config.h>
#include <libgnomeprint/gnome-print-job.h>
#include <libgnomeprint/private/gpa-list.h>
#include <libgnomeprint/private/gpa-node.h>
#include <libgnomeprint/private/gpa-printer.h>
#include <libgnomeprint/private/gnome-print-config-private.h>

#include <libgnomeprintui/gnome-font-dialog.h>
#include <libgnomeprintui/gnome-print-config-dialog.h>
#include <libgnomeprintui/gnome-print-dialog.h>
#include <libgnomeprintui/gnome-print-job-preview.h>
#include <libgnomeprintui/gnome-print-paper-selector.h>
#include <libgnomeprintui/gnome-print-unit-selector.h>
#include <libgnomeprintui/gpaui/gpa-printer-selector.h>

static void
pump_events (void)
{
	while (gtk_events_pending ())
		gtk_main_iteration_do (FALSE);
}

static gboolean
wait_timeout_cb (gpointer data)
{
	gtk_main_quit ();
	return FALSE;
}

static void
run_for_ms (guint ms)
{
	g_timeout_add (ms, wait_timeout_cb, NULL);
	gtk_main ();
}

static GtkWidget *
find_widget_by_stock_id (GtkWidget *root, const gchar *stock_id)
{
	if (GTK_IS_TOOL_BUTTON (root)) {
		const gchar *id = gtk_tool_button_get_stock_id (GTK_TOOL_BUTTON (root));
		if (id != NULL && strcmp (id, stock_id) == 0)
			return root;
	}
	if (GTK_IS_CONTAINER (root)) {
		GList *children = gtk_container_get_children (GTK_CONTAINER (root));
		GList *l;
		GtkWidget *found = NULL;
		for (l = children; l != NULL && found == NULL; l = l->next)
			found = find_widget_by_stock_id (GTK_WIDGET (l->data), stock_id);
		g_list_free (children);
		return found;
	}
	return NULL;
}

static GtkWidget *
find_menu_in_widget (GtkWidget *w)
{
	if (GTK_IS_MENU (w) && gtk_widget_get_visible (w))
		return w;
	if (GTK_IS_CONTAINER (w)) {
		GList *children = gtk_container_get_children (GTK_CONTAINER (w));
		GList *l;
		GtkWidget *found = NULL;
		for (l = children; l != NULL && found == NULL; l = l->next)
			found = find_menu_in_widget (GTK_WIDGET (l->data));
		g_list_free (children);
		return found;
	}
	return NULL;
}

static GtkWidget *
find_popup_menu (void)
{
	GList *toplevels = gtk_window_list_toplevels ();
	GList *l;
	GtkWidget *menu = NULL;

	for (l = toplevels; l != NULL && menu == NULL; l = l->next)
		menu = find_menu_in_widget (GTK_WIDGET (l->data));
	g_list_free (toplevels);
	return menu;
}

static GnomePrintJob *
make_sample_job (void)
{
	GnomePrintJob *job;
	GnomePrintContext *gpc;

	job = gnome_print_job_new (NULL);
	g_assert_nonnull (job);
	gpc = gnome_print_job_get_context (job);
	g_assert_nonnull (gpc);

	gnome_print_beginpage (gpc, (const guchar *) "1");
	gnome_print_moveto (gpc, 72.0, 72.0);
	gnome_print_lineto (gpc, 200.0, 200.0);
	gnome_print_stroke (gpc);
	gnome_print_showpage (gpc);

	gnome_print_beginpage (gpc, (const guchar *) "2");
	gnome_print_moveto (gpc, 100.0, 100.0);
	gnome_print_lineto (gpc, 250.0, 250.0);
	gnome_print_stroke (gpc);
	gnome_print_showpage (gpc);

	gnome_print_job_close (job);
	g_object_unref (gpc);

	return job;
}

static gint critical_count = 0;

static gboolean
count_criticals_fatal_handler (const gchar *log_domain,
			       GLogLevelFlags log_level,
			       const gchar *message,
			       gpointer user_data)
{
	if (log_level & G_LOG_LEVEL_CRITICAL) {
		g_printerr ("UNEXPECTED CRITICAL [%s]: %s\n", log_domain ? log_domain : "", message);
		critical_count++;
	}
	return FALSE;
}

static void
test_printer_selector_icon_refcount_and_missing (void)
{
	GnomePrintConfig *config;
	GtkWidget *win;
	GtkWidget *selector;
	GtkTreeView *tv;
	GtkTreeModel *model;
	GtkTreeViewColumn *col;
	GtkTreeIter iter;
	GPANode *printer = NULL;
	GPANode *settings_list;
	GPANode *settings;
	guint sl_ref_before, s_ref_before;
	guint sl_ref_after, s_ref_after;
	GtkIconTheme *theme;
	gchar **saved_paths = NULL;
	gint saved_n = 0;
	const gchar *empty_paths[1] = { "/nonexistent-icon-theme-dir" };

	config = gnome_print_config_default ();
	g_assert_nonnull (config);

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	selector = gpa_widget_new (GPA_TYPE_PRINTER_SELECTOR, config);
	g_assert_nonnull (selector);
	gtk_container_add (GTK_CONTAINER (win), selector);
	gtk_widget_show_all (win);
	pump_events ();

	tv = GTK_TREE_VIEW (GPA_PRINTER_SELECTOR (selector)->treeview);
	g_assert_true (GTK_IS_TREE_VIEW (tv));
	model = gtk_tree_view_get_model (tv);
	g_assert_true (gtk_tree_model_get_iter_first (model, &iter));
	gtk_tree_model_get (model, &iter, 0, &printer, -1);
	g_assert_true (GPA_IS_NODE (printer));

	settings_list = gpa_node_get_child_from_path (printer, (const guchar *) "Settings");
	g_assert_nonnull (settings_list);
	settings = gpa_list_get_default (GPA_LIST (settings_list));
	g_assert_nonnull (settings);

	col = gtk_tree_view_get_column (tv, 0);
	g_assert_nonnull (col);

	/* 1. Trigger set_printer_icon multiple times and verify refcounts do not leak */
	sl_ref_before = G_OBJECT (settings_list)->ref_count;
	s_ref_before = G_OBJECT (settings)->ref_count;
	gtk_tree_view_column_cell_set_cell_data (col, model, &iter, FALSE, FALSE);
	gtk_tree_view_column_cell_set_cell_data (col, model, &iter, FALSE, FALSE);
	sl_ref_after = G_OBJECT (settings_list)->ref_count;
	s_ref_after = G_OBJECT (settings)->ref_count;

	g_assert_cmpuint (sl_ref_after, ==, sl_ref_before);
	g_assert_cmpuint (s_ref_after, ==, s_ref_before);

	gpa_node_unref (settings);
	gpa_node_unref (settings_list);

	/* 2. Empty icon search path + printer stub without Settings must not emit criticals or crash */
	theme = gtk_icon_theme_get_default ();
	gtk_icon_theme_get_search_path (theme, &saved_paths, &saved_n);
	gtk_icon_theme_set_search_path (theme, empty_paths, 1);

	critical_count = 0;
	g_test_log_set_fatal_handler (count_criticals_fatal_handler, NULL);

	{
		GtkListStore *store = GTK_LIST_STORE (GPA_PRINTER_SELECTOR (selector)->model);
		GPANode *stub = gpa_printer_new_stub ("StubNoSettings", "StubNoSettings", NULL);
		GtkTreeIter stub_iter;

		g_assert_nonnull (stub);
		gtk_list_store_append (store, &stub_iter);
		gtk_list_store_set (store, &stub_iter, 0, stub, -1);
		gtk_tree_view_column_cell_set_cell_data (col, GTK_TREE_MODEL (store), &stub_iter, FALSE, FALSE);
		gtk_list_store_remove (store, &stub_iter);
		gpa_node_unref (stub);
	}

	g_test_log_set_fatal_handler (NULL, NULL);
	gtk_icon_theme_set_search_path (theme, (const gchar **) saved_paths, saved_n);
	g_strfreev (saved_paths);

	g_assert_cmpint (critical_count, ==, 0);

	gtk_widget_destroy (win);
	pump_events ();
	gnome_print_config_unref (config);
}

static void
test_job_preview_allow_cut_copy_and_popup (void)
{
	GnomePrintJob *job;
	GtkWidget *preview;
	GtkWidget *edit_btn;
	GtkWidget *paste_btn;
	GtkWidget *multi_btn;
	GtkWidget *menu;
	GtkClipboard *clipboard;
	gpointer weak_menu = NULL;

	job = make_sample_job ();
	preview = gnome_print_job_preview_new (job, (const guchar *) "Preview Test");
	g_assert_nonnull (preview);
	gtk_widget_show (preview);
	pump_events ();

	edit_btn = find_widget_by_stock_id (preview, GTK_STOCK_EDIT);
	paste_btn = find_widget_by_stock_id (preview, GTK_STOCK_PASTE);
	multi_btn = find_widget_by_stock_id (preview, GTK_STOCK_DND_MULTIPLE);
	g_assert_nonnull (edit_btn);
	g_assert_nonnull (paste_btn);
	g_assert_nonnull (multi_btn);

	/* 1. Enter edit mode and put plain text on clipboard so GNOME_PRINT_META is NOT present.
	 *    allow_cut_copy(jp, FALSE) must desensitize the paste action. */
	gtk_toggle_tool_button_set_active (GTK_TOGGLE_TOOL_BUTTON (edit_btn), TRUE);
	pump_events ();

	clipboard = gtk_clipboard_get_for_display (
		gtk_widget_get_display (preview), GDK_SELECTION_CLIPBOARD);
	gtk_clipboard_set_text (clipboard, "plain-text-not-meta", -1);
	run_for_ms (150);

	g_assert_false (gtk_widget_get_sensitive (paste_btn));

	/* 2. Open the multi-page popup menu, verify floating ref was sunk, close cleanly */
	gtk_action_activate (gtk_activatable_get_related_action (GTK_ACTIVATABLE (multi_btn)));
	pump_events ();

	menu = find_popup_menu ();
	g_assert_nonnull (menu);
	g_assert_false (g_object_is_floating (menu));
	weak_menu = menu;
	g_object_add_weak_pointer (G_OBJECT (menu), &weak_menu);

	g_signal_emit_by_name (menu, "selection_done");
	pump_events ();
	g_assert_null (weak_menu);

	gtk_widget_destroy (preview);
	pump_events ();
	g_object_unref (job);
}

static void
test_dialogs_and_widgets (void)
{
	GnomePrintJob *job;
	GnomePrintConfig *config;
	GtkWidget *dlg;
	GtkWidget *font_dlg;
	GtkWidget *cfg_dlg;
	GtkWidget *win;
	GtkWidget *paper_sel;
	GtkWidget *unit_sel;
	GnomePrintRangeType range;
	gint start = 0, end = 0;

	job = make_sample_job ();
	config = gnome_print_job_get_config (job);
	g_assert_nonnull (config);

	dlg = gnome_print_dialog_new (
		job,
		(const guchar *) "Print Dialog Test",
		GNOME_PRINT_DIALOG_RANGE | GNOME_PRINT_DIALOG_COPIES);
	g_assert_true (GNOME_IS_PRINT_DIALOG (dlg));
	gnome_print_dialog_construct_range_page (
		GNOME_PRINT_DIALOG (dlg),
		GNOME_PRINT_RANGE_ALL | GNOME_PRINT_RANGE_RANGE,
		1, 5, (const guchar *) "A", (const guchar *) "P");
	gtk_widget_show (dlg);
	pump_events ();

	range = gnome_print_dialog_get_range (GNOME_PRINT_DIALOG (dlg));
	g_assert_cmpint ((int) range, ==, (int) GNOME_PRINT_RANGE_ALL);
	g_assert_cmpint ((int) gnome_print_dialog_get_range_page (GNOME_PRINT_DIALOG (dlg), &start, &end), ==, (int) GNOME_PRINT_RANGE_ALL);
	gtk_widget_destroy (dlg);

	font_dlg = gnome_font_dialog_new ("Font Dialog Test");
	g_assert_true (GNOME_IS_FONT_DIALOG (font_dlg));
	gtk_widget_show (font_dlg);
	pump_events ();
	gtk_widget_destroy (font_dlg);

	cfg_dlg = gnome_print_config_dialog_new (config);
	g_assert_true (GNOME_IS_PRINT_CONFIG_DIALOG (cfg_dlg));
	gtk_widget_show (cfg_dlg);
	pump_events ();
	gtk_widget_destroy (cfg_dlg);

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	paper_sel = gnome_paper_selector_new_with_flags (config, GNOME_PAPER_SELECTOR_MARGINS);
	g_assert_true (GNOME_IS_PAPER_SELECTOR (paper_sel));
	gtk_container_add (GTK_CONTAINER (win), paper_sel);
	gtk_widget_show_all (win);
	pump_events ();
	gtk_widget_destroy (win);

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	unit_sel = gnome_print_unit_selector_new (GNOME_PRINT_UNIT_ABSOLUTE);
	g_assert_true (GNOME_IS_PRINT_UNIT_SELECTOR (unit_sel));
	gtk_container_add (GTK_CONTAINER (win), unit_sel);
	gtk_widget_show_all (win);
	pump_events ();
	gtk_widget_destroy (win);

	pump_events ();
	gnome_print_config_unref (config);
	g_object_unref (job);
}

int
main (int argc, char **argv)
{
	gtk_test_init (&argc, &argv, NULL);

	g_test_add_func ("/libgnomeprintui/printer_selector_icon", test_printer_selector_icon_refcount_and_missing);
	g_test_add_func ("/libgnomeprintui/job_preview_cut_copy_and_popup", test_job_preview_allow_cut_copy_and_popup);
	g_test_add_func ("/libgnomeprintui/dialogs_and_widgets", test_dialogs_and_widgets);

	return g_test_run ();
}
