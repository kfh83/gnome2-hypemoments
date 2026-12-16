#include <config.h>

#include <gconf/gconf-client.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <gtkmozembed.h>
#include <libgnome/gnome-program.h>
#include <libgnomeui/gnome-ui-init.h>
#include <libgnomevfs/gnome-vfs.h>
#include <string.h>

#include "yelp-bookmarks.h"
#include "yelp-settings.h"
#include "yelp-window.h"

gboolean main_running = TRUE;

static gchar *temp_dir = NULL;

static void
load_schemas (void)
{
	const gchar *schemas = g_getenv ("TEST_SCHEMAS");
	const gchar *gconftool = g_getenv ("TEST_GCONFTOOL");
	g_autofree gchar *opt = NULL;
	gchar *argv[3];
	gint status = -1;

	g_assert_nonnull (schemas);
	g_assert_nonnull (gconftool);

	opt = g_strconcat ("--install-schema-file=", schemas, NULL);
	argv[0] = (gchar *) gconftool;
	argv[1] = opt;
	argv[2] = NULL;

	g_assert_true (g_spawn_sync (NULL, argv, NULL,
				     G_SPAWN_STDOUT_TO_DEV_NULL,
				     NULL, NULL, NULL, NULL,
				     &status, NULL));
	g_assert_cmpint (status, ==, 0);
}

static void
pump_events (guint ms)
{
	gint64 end = g_get_monotonic_time () + (gint64) ms * 1000;

	while (g_get_monotonic_time () < end) {
		while (g_main_context_iteration (NULL, FALSE))
			;
		g_usleep (2000);
	}
}

typedef struct {
	const gchar *name;
	GtkWidget *found;
} FindWidget;

static void
find_widget_cb (GtkWidget *widget, gpointer data)
{
	FindWidget *fw = data;
	if (fw->found)
		return;
	if (gtk_widget_get_name (widget) && g_str_equal (gtk_widget_get_name (widget), fw->name)) {
		fw->found = widget;
		return;
	}
	if (GTK_IS_CONTAINER (widget))
		gtk_container_forall (GTK_CONTAINER (widget), find_widget_cb, fw);
}

static GtkWidget *
find_named_widget (GtkWidget *root, const gchar *name)
{
	FindWidget fw = { name, NULL };
	find_widget_cb (root, &fw);
	return fw.found;
}

static void
test_empty_window_destroy (void)
{
	/* Destroying a window before any document is loaded used to call
	 * yelp_doc_info_get_pager (NULL) in window_disconnect. */
	GtkWidget *win = yelp_window_new (NULL, NULL);
	gtk_widget_show (win);
	pump_events (50);
	gtk_widget_destroy (win);
	pump_events (50);
}

static void
test_navigation_history_and_find (void)
{
	g_autofree gchar *html_path = g_build_filename (temp_dir, "first.html", NULL);
	g_autofree gchar *html_uri = g_strconcat ("file://", html_path, NULL);
	g_autofree gchar *xml_path = g_build_filename (temp_dir, "guide.xml", NULL);
	g_autofree gchar *xml_uri = g_strconcat ("file://", xml_path, "#sec1", NULL);
	GtkWidget *win;
	GtkUIManager *ui;
	GtkAction *go_back;
	GtkAction *go_forward;
	GtkAction *find_action;

	g_assert_true (g_file_set_contents (
		html_path,
		"<html><head><title>First HTML</title></head>"
		"<body><p>Needle word here</p></body></html>",
		-1, NULL));
	g_assert_true (g_file_set_contents (
		xml_path,
		"<?xml version=\"1.0\"?>\n"
		"<article id=\"index\"><title>Guide</title>"
		"<sect1 id=\"sec1\"><title>Section One</title>"
		"<para>DocBook needle text</para></sect1></article>\n",
		-1, NULL));

	win = yelp_window_new (NULL, NULL);
	gtk_widget_show (win);
	ui = yelp_window_get_ui_manager (YELP_WINDOW (win));
	go_back = gtk_ui_manager_get_action (ui, "/ui/menubar/GoMenu/GoBack");
	go_forward = gtk_ui_manager_get_action (ui, "/ui/menubar/GoMenu/GoForward");
	find_action = gtk_ui_manager_get_action (ui, "/ui/menubar/EditMenu/Find");
	g_assert_nonnull (go_back);
	g_assert_nonnull (go_forward);
	g_assert_nonnull (find_action);

	yelp_window_load (YELP_WINDOW (win), html_uri);
	pump_events (150);
	g_assert_cmpstr (gtk_window_get_title (GTK_WINDOW (win)), ==, "First HTML");
	g_assert_false (gtk_action_get_sensitive (go_back));

	/* Open Find bar and search inside the loaded HTML page. */
	gtk_action_activate (find_action);
	pump_events (50);
	{
		GtkWidget *focus = gtk_window_get_focus (GTK_WINDOW (win));
		g_assert_true (GTK_IS_ENTRY (focus));
		gtk_entry_set_text (GTK_ENTRY (focus), "Needle");
		pump_events (100);
	}

	/* Navigate to DocBook XML, then test Back and Forward. */
	yelp_window_load (YELP_WINDOW (win), xml_uri);
	pump_events (400);
	g_assert_true (gtk_action_get_sensitive (go_back));
	g_assert_false (gtk_action_get_sensitive (go_forward));

	gtk_action_activate (go_back);
	pump_events (150);
	g_assert_cmpstr (gtk_window_get_title (GTK_WINDOW (win)), ==, "First HTML");
	g_assert_true (gtk_action_get_sensitive (go_forward));

	gtk_action_activate (go_forward);
	pump_events (200);
	g_assert_true (gtk_action_get_sensitive (go_back));

	gtk_widget_destroy (win);
	pump_events (50);
}

static void
test_preferences_and_bookmarks (void)
{
	GConfClient *client = gconf_client_get_default ();
	GtkWidget *win = yelp_window_new (NULL, NULL);
	GtkWidget *prefs = NULL;
	GtkWidget *use_caret_cb;
	GtkWidget *bk_dialog = NULL;
	GtkWidget *bk_view;
	GtkWidget *remove_btn;
	GtkTreeModel *model;
	GtkTreeIter top_iter, child_iter;
	GtkTreeSelection *sel;
	g_autofree gchar *xbel_path = g_build_filename (g_get_home_dir (), ".gnome2",
							"yelp-bookmarks.xbel", NULL);
	g_autofree gchar *xbel_text = NULL;
	GList *toplevels;

	/* Set use_caret = TRUE before opening preferences; verify checkbox initializes active. */
	gconf_client_set_bool (client, "/apps/yelp/use_caret", TRUE, NULL);
	pump_events (50);

	yelp_settings_open_preferences ();
	pump_events (100);

	toplevels = gtk_window_list_toplevels ();
	for (GList *l = toplevels; l != NULL; l = l->next) {
		if (find_named_widget (GTK_WIDGET (l->data), "use_caret") != NULL) {
			prefs = GTK_WIDGET (l->data);
			break;
		}
	}
	g_list_free (toplevels);
	g_assert_nonnull (prefs);

	use_caret_cb = find_named_widget (prefs, "use_caret");
	g_assert_nonnull (use_caret_cb);
	g_assert_true (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (use_caret_cb)));
	gtk_widget_hide (prefs);

	/* Seed bookmarks file with ONLY a doc bookmark (no TOC bookmark), then remove it
	 * via Edit Bookmarks to exercise bookmarks_ensure_valid with have_toc == FALSE. */
	{
		g_autofree gchar *g2dir = g_build_filename (g_get_home_dir (), ".gnome2", NULL);
		const gchar *xbel =
			"<?xml version=\"1.0\"?>\n"
			"<xbel version=\"1.0\">\n"
			"  <bookmark href=\"file:///tmp/one.html\">\n"
			"    <title>One &amp; Only</title>\n"
			"  </bookmark>\n"
			"</xbel>\n";
		g_assert_cmpint (g_mkdir_with_parents (g2dir, 0700), ==, 0);
		g_assert_true (g_file_set_contents (xbel_path, xbel, -1, NULL));
	}

	yelp_bookmarks_init ();
	yelp_bookmarks_edit ();
	pump_events (100);

	toplevels = gtk_window_list_toplevels ();
	for (GList *l = toplevels; l != NULL; l = l->next) {
		if (find_named_widget (GTK_WIDGET (l->data), "bookmarks_view") != NULL) {
			bk_dialog = GTK_WIDGET (l->data);
			break;
		}
	}
	g_list_free (toplevels);
	g_assert_nonnull (bk_dialog);

	bk_view = find_named_widget (bk_dialog, "bookmarks_view");
	remove_btn = find_named_widget (bk_dialog, "remove_button");
	g_assert_nonnull (bk_view);
	g_assert_nonnull (remove_btn);

	model = gtk_tree_view_get_model (GTK_TREE_VIEW (bk_view));
	g_assert_true (gtk_tree_model_get_iter_first (model, &top_iter));
	g_assert_true (gtk_tree_model_iter_children (model, &child_iter, &top_iter));

	sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (bk_view));
	gtk_tree_selection_select_iter (sel, &child_iter);
	pump_events (50);

	/* Removing the only DOC bookmark triggers bookmarks_ensure_valid with have_toc == FALSE. */
	gtk_button_clicked (GTK_BUTTON (remove_btn));
	pump_events (50);

	/* Tree must now be empty and bookmarks file rewritten cleanly. */
	g_assert_false (gtk_tree_model_get_iter_first (model, &top_iter));
	g_assert_true (g_file_get_contents (xbel_path, &xbel_text, NULL, NULL));
	g_assert_null (strstr (xbel_text, "file:///tmp/one.html"));

	gtk_widget_hide (bk_dialog);
	gtk_widget_destroy (win);
	g_object_unref (client);
	pump_events (50);
}

static void
rm_rf (const gchar *path)
{
	if (g_file_test (path, G_FILE_TEST_IS_DIR)) {
		GDir *dir = g_dir_open (path, 0, NULL);
		if (dir) {
			const gchar *name;
			while ((name = g_dir_read_name (dir)) != NULL) {
				g_autofree gchar *child = g_build_filename (path, name, NULL);
				rm_rf (child);
			}
			g_dir_close (dir);
		}
		g_rmdir (path);
	} else {
		g_unlink (path);
	}
}

int
main (int argc, char **argv)
{
	g_autoptr (GError) error = NULL;
	GnomeProgram *program;
	const gchar *moz_home;
	g_autofree gchar *profile_dir = NULL;
	int rc;

	g_test_init (&argc, &argv, NULL);
	program = gnome_program_init (PACKAGE, VERSION, LIBGNOMEUI_MODULE,
				      argc, argv,
				      GNOME_PARAM_NONE);
	g_assert_nonnull (program);
	g_assert_true (gnome_vfs_init ());
	load_schemas ();
	yelp_settings_init ();
	yelp_bookmarks_init ();

	temp_dir = g_dir_make_tmp ("yelp-window-test-XXXXXX", &error);
	g_assert_no_error (error);

	moz_home = g_getenv ("MOZILLA_FIVE_HOME");
	gtk_moz_embed_set_comp_path ((char *) (moz_home ? moz_home : MOZILLA_HOME));
	profile_dir = g_build_filename (temp_dir, "mozilla-profile", NULL);
	g_assert_cmpint (g_mkdir_with_parents (profile_dir, 0700), ==, 0);
	gtk_moz_embed_set_profile_path (profile_dir, "yelp-window");

	g_test_add_func ("/yelp/window/empty-destroy", test_empty_window_destroy);
	g_test_add_func ("/yelp/window/navigation-history-find", test_navigation_history_and_find);
	g_test_add_func ("/yelp/window/preferences-and-bookmarks", test_preferences_and_bookmarks);

	rc = g_test_run ();

	rm_rf (temp_dir);
	g_free (temp_dir);
	gnome_vfs_shutdown ();
	g_object_unref (program);

	return rc;
}
