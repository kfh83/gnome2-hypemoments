/* The menu of recent documents, which other programs add to */
#include <glib/gstdio.h>
#include <string.h>
#include "panel-recent.h"
#include "session.h"

/* Adds a document as another program does. */
static void
add_document (const char *uri, gboolean is_private)
{
	GtkRecentData data = {
		.mime_type = "text/x-panel-test",
		.app_name = "another program",
		.app_exec = "another-program %u",
		.is_private = is_private
	};

	g_assert_true (gtk_recent_manager_add_full (gtk_recent_manager_get_default (), uri, &data));
}

static gboolean
has_count (gconstpointer count)
{
	int size;

	g_object_get (gtk_recent_manager_get_default (), "size", &size, NULL);
	return size == GPOINTER_TO_INT (count);
}

static void
clear_documents (void)
{
	gtk_recent_manager_purge_items (gtk_recent_manager_get_default (), NULL);
	session_wait (has_count, GINT_TO_POINTER (0));
}

static GtkWidget *
get_recent_menu (GtkWidget *menu)
{
	GtkWidget *item;

	panel_recent_append_documents_menu (menu);
	item = session_find_widget (menu, GTK_TYPE_MENU_ITEM, "Recent Documents");
	g_assert_nonnull (item);
	return item;
}

typedef struct {
	GtkWidget *menu;
	const char *text;
} Entry;

static gboolean
has_entry (gconstpointer data)
{
	const Entry *entry = data;

	return session_find_widget (entry->menu, GTK_TYPE_MENU_ITEM, entry->text) != NULL;
}

static gboolean
is_insensitive (gconstpointer widget)
{
	return !gtk_widget_get_sensitive ((GtkWidget *) widget);
}

static void
test_menu (void)
{
	GtkWidget *menu = g_object_ref_sink (gtk_menu_new ());
	GtkWidget *item = get_recent_menu (menu), *submenu = gtk_menu_item_get_submenu (GTK_MENU_ITEM (item));

	g_assert_false (gtk_widget_get_sensitive (item));
	add_document ("file:///a%20letter", FALSE);
	add_document ("file:///hidden", TRUE);
	session_wait (has_count, GINT_TO_POINTER (2));
	session_wait (has_entry, &(Entry) { submenu, "a letter" });
	g_assert_true (gtk_widget_get_sensitive (item));
	g_assert_false (has_entry (&(Entry) { submenu, "hidden" }));
	g_assert_true (has_entry (&(Entry) { submenu, "Clear Recent Documents" }));
	clear_documents ();
	session_wait (is_insensitive, item);
	gtk_widget_destroy (menu);
	g_object_unref (menu);
}

static gboolean
has_file (gconstpointer path)
{
	return g_file_test (path, G_FILE_TEST_EXISTS);
}

/* The program for the document's type gets it. */
static void
test_open (void)
{
	GtkWidget *menu = g_object_ref_sink (gtk_menu_new ());
	GtkWidget *submenu = gtk_menu_item_get_submenu (GTK_MENU_ITEM (get_recent_menu (menu)));
	g_autofree char *document = g_build_filename (g_get_home_dir (), "a letter", NULL);
	g_autofree char *copy = g_strconcat (document, ".opened", NULL);
	g_autofree char *uri = g_filename_to_uri (document, NULL, NULL);

	g_assert_true (g_file_set_contents (document, "text", -1, NULL));
	add_document (uri, FALSE);
	session_wait (has_entry, &(Entry) { submenu, "a letter" });
	gtk_menu_item_activate (GTK_MENU_ITEM (session_find_widget (submenu, GTK_TYPE_MENU_ITEM, "a letter")));
	session_wait (has_file, copy);
	clear_documents ();
	gtk_widget_destroy (menu);
	g_object_unref (menu);
}

static void
test_clear (void)
{
	GtkWidget *menu = g_object_ref_sink (gtk_menu_new ());
	GtkWidget *submenu = gtk_menu_item_get_submenu (GTK_MENU_ITEM (get_recent_menu (menu))), *dialog;

	add_document ("file:///a", FALSE);
	session_wait (has_count, GINT_TO_POINTER (1));
	gtk_menu_item_activate (GTK_MENU_ITEM (session_find_widget (submenu, GTK_TYPE_MENU_ITEM, "Clear Recent Documents")));
	dialog = session_find_window ("Clear the Recent Documents list?");
	g_assert_nonnull (dialog);
	gtk_dialog_response (GTK_DIALOG (dialog), GTK_RESPONSE_ACCEPT);
	session_wait (has_count, GINT_TO_POINTER (0));
	gtk_widget_destroy (menu);
	g_object_unref (menu);
}

/* A program for the test's own file type */
static void
add_program (void)
{
	g_autofree char *folder = g_build_filename (g_get_home_dir (), ".local/share/applications", NULL);
	g_autofree char *entry = g_build_filename (folder, "opener.desktop", NULL);
	g_autofree char *defaults = g_build_filename (folder, "defaults.list", NULL);
	g_autofree char *cache = g_build_filename (folder, "mimeinfo.cache", NULL);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_true (g_file_set_contents (entry,
		"[Desktop Entry]\nType=Application\nName=Opener\nMimeType=text/x-panel-test;\n"
		"Exec=sh -c 'cp \"$0\" \"$0.opened\"' %f\n", -1, NULL));
	g_assert_true (g_file_set_contents (defaults, "[Default Applications]\ntext/x-panel-test=opener.desktop\n", -1, NULL));
	g_assert_true (g_file_set_contents (cache, "[MIME Cache]\ntext/x-panel-test=opener.desktop;\n", -1, NULL));
}

int
main (int argc, char **argv)
{
	add_program ();
	session_start (&argc, &argv, "failed to load applet");

	g_test_add_func ("/recent/menu", test_menu);
	g_test_add_func ("/recent/open", test_open);
	g_test_add_func ("/recent/clear", test_clear);
	return session_run ();
}
