/* The widget that edits a desktop item */
#include "session.h"

#include <glib/gstdio.h>
#include <libgnomeui/gnome-ditem-edit.h>

typedef struct {
	GtkWidget      *window;
	GnomeDItemEdit *editor;
} Fixture;

static void
set_up (Fixture *fixture, gconstpointer text)
{
	GnomeDesktopItem *item = gnome_desktop_item_new_from_string (NULL, text, strlen (text), 0, NULL);

	fixture->window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	fixture->editor = GNOME_DITEM_EDIT (gnome_ditem_edit_new ());
	gtk_container_add (GTK_CONTAINER (fixture->window), GTK_WIDGET (fixture->editor));
	gtk_widget_show_all (fixture->window);
	gnome_ditem_edit_set_ditem (fixture->editor, item);
	gnome_desktop_item_unref (item);
	run_pending ();
}

static void
tear_down (Fixture *fixture, gconstpointer text)
{
	gtk_widget_destroy (fixture->window);
}

/* A widget of the given type, counted in the order of creation */
static GtkWidget *
find (GtkWidget *widget, GType type, int *index)
{
	g_autoptr(GList) children = NULL;
	GtkWidget *found = NULL;
	GList *l;

	if (G_OBJECT_TYPE (widget) == type && (*index)-- == 0)
		return widget;
	if (!GTK_IS_CONTAINER (widget))
		return NULL;
	children = gtk_container_get_children (GTK_CONTAINER (widget));
	for (l = children; l != NULL && found == NULL; l = l->next)
		found = find (l->data, type, index);
	return found;
}

static GtkWidget *
entry_with_text (GtkWidget *root, const char *text)
{
	GtkWidget *entry;
	int i;

	for (i = 0; ; i++) {
		int index = i;

		entry = find (root, GTK_TYPE_ENTRY, &index);
		g_assert_nonnull (entry);
		if (strcmp (gtk_entry_get_text (GTK_ENTRY (entry)), text) == 0)
			return entry;
	}
}

static void
select_language (Fixture *fixture, const char *language)
{
	int index = 0;
	GtkTreeView *list = GTK_TREE_VIEW (find (fixture->window, GTK_TYPE_TREE_VIEW, &index));
	GtkTreeModel *model = gtk_tree_view_get_model (list);
	GtkTreeIter iter;
	gboolean more;

	for (more = gtk_tree_model_get_iter_first (model, &iter); more; more = gtk_tree_model_iter_next (model, &iter)) {
		g_autofree char *row = NULL;

		gtk_tree_model_get (model, &iter, 0, &row, -1);
		if (strcmp (row, language) == 0)
			gtk_tree_selection_select_iter (gtk_tree_view_get_selection (list), &iter);
	}
}

static void
click (Fixture *fixture, const char *label)
{
	int i;

	for (i = 0; ; i++) {
		int index = i;
		GtkWidget *button = find (fixture->window, GTK_TYPE_BUTTON, &index);

		g_assert_nonnull (button);
		if (g_strcmp0 (gtk_button_get_label (GTK_BUTTON (button)), label) == 0) {
			gtk_button_clicked (GTK_BUTTON (button));
			return;
		}
	}
}

static const char *
get (Fixture *fixture, const char *key)
{
	return gnome_desktop_item_get_string (gnome_ditem_edit_get_ditem (fixture->editor), key);
}

#define ITEM "[Desktop Entry]\nEncoding=UTF-8\nName=Editor\nName[de]=Schreiber\nComment=Edits text\n" \
	"Type=Application\nExec=editor\nIcon=no-such-icon\nTerminal=true\n"

static void
test_changed_name (Fixture *fixture, gconstpointer text)
{
	gtk_entry_set_text (GTK_ENTRY (entry_with_text (fixture->window, "Editor")), "Text editor");

	/* The text stays in the language that it was shown in. */
	g_assert_cmpstr (get (fixture, "Name"), ==, "Text editor");
	g_assert_cmpstr (get (fixture, "Name[en_US]"), ==, NULL);
	g_assert_cmpstr (get (fixture, "Name[de]"), ==, "Schreiber");
	g_assert_cmpstr (get (fixture, "Comment"), ==, "Edits text");
	g_assert_cmpstr (get (fixture, "Comment[en_US]"), ==, NULL);
	g_assert_cmpstr (get (fixture, "Comment[de]"), ==, NULL);

	g_assert_cmpstr (get (fixture, "Icon"), ==, "no-such-icon");
	g_assert_cmpstr (get (fixture, "TryExec"), ==, NULL);
	g_assert_cmpstr (get (fixture, "GenericName"), ==, NULL);
	g_assert_cmpstr (get (fixture, "Exec"), ==, "editor");
	g_assert_cmpstr (get (fixture, "Terminal"), ==, "true");
}

static void
test_removed_translation (Fixture *fixture, gconstpointer text)
{
	GnomeDesktopItem *item;

	select_language (fixture, "de");
	gtk_entry_set_text (GTK_ENTRY (entry_with_text (fixture->window, "Schreiber")), "Textschreiber");
	gtk_entry_set_text (GTK_ENTRY (entry_with_text (fixture->window, "de")), "nl");
	click (fixture, "_Add/Set");
	g_assert_cmpstr (get (fixture, "Name[nl]"), ==, "Textschreiber");
	g_assert_cmpstr (get (fixture, "Name[de]"), ==, "Schreiber");

	/* A new editor lists the added language too. */
	item = gnome_desktop_item_copy (gnome_ditem_edit_get_ditem (fixture->editor));
	gnome_ditem_edit_set_ditem (fixture->editor, item);
	gnome_desktop_item_unref (item);
	select_language (fixture, "nl");
	click (fixture, "Re_move");
	g_assert_cmpstr (get (fixture, "Name[nl]"), ==, NULL);
	g_assert_cmpstr (get (fixture, "Name[de]"), ==, "Schreiber");
}

static void
test_added_current_language (Fixture *fixture, gconstpointer text)
{
	select_language (fixture, "de");
	gtk_entry_set_text (GTK_ENTRY (entry_with_text (fixture->window, "Schreiber")), "Colour editor");
	gtk_entry_set_text (GTK_ENTRY (entry_with_text (fixture->window, "de")), "en");
	click (fixture, "_Add/Set");

	/* The second look at the item must not mix up the two texts. */
	gnome_ditem_edit_get_ditem (fixture->editor);
	gtk_entry_set_text (GTK_ENTRY (entry_with_text (fixture->window, "Edits text")), "Edits");
	g_assert_cmpstr (get (fixture, "Name[en]"), ==, "Colour editor");
	g_assert_cmpstr (get (fixture, "Name"), ==, "Editor");
}

static void
test_icon (Fixture *fixture, gconstpointer text)
{
	g_autofree char *shown = gnome_ditem_edit_get_icon (fixture->editor);
	g_autofree char *picked = NULL;
	g_autofree char *path = NULL;
	GdkPixbuf *image = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 48, 48);
	int index = 0;

	g_assert_cmpstr (shown, ==, NULL);
	g_close (g_file_open_tmp ("icon-XXXXXX.png", &path, NULL), NULL);
	gdk_pixbuf_fill (image, 0);
	gdk_pixbuf_save (image, path, "png", NULL, NULL);
	g_object_unref (image);
	gnome_icon_entry_set_filename (GNOME_ICON_ENTRY (find (fixture->window, GNOME_TYPE_ICON_ENTRY, &index)), path);
	picked = gnome_ditem_edit_get_icon (fixture->editor);
	g_assert_cmpstr (picked, ==, path);
	g_assert_cmpstr (get (fixture, "Icon"), ==, path);
	g_unlink (path);
}

static void
test_clear (Fixture *fixture, gconstpointer text)
{
	GtkWidget *name;

	gnome_ditem_edit_clear (fixture->editor);
	g_assert_cmpstr (get (fixture, "Exec"), ==, NULL);
	g_assert_cmpstr (get (fixture, "Terminal"), ==, "false");
	g_assert_cmpstr (get (fixture, "Name"), ==, NULL);

	/* A new text is the untranslated one, whatever the language. */
	gnome_ditem_edit_grab_focus (fixture->editor);
	name = gtk_window_get_focus (GTK_WINDOW (fixture->window));
	gtk_entry_set_text (GTK_ENTRY (name), "N");
	g_assert_cmpstr (get (fixture, "Name"), ==, "N");
	gtk_entry_set_text (GTK_ENTRY (name), "New");
	g_assert_cmpstr (get (fixture, "Name"), ==, "New");
}

static void
test_entry_type (Fixture *fixture, gconstpointer text)
{
	gnome_ditem_edit_get_ditem (fixture->editor);
	gnome_ditem_edit_set_entry_type (fixture->editor, "Link");
	g_assert_cmpstr (get (fixture, "Type"), ==, "Link");
	gnome_ditem_edit_set_directory_only (fixture->editor, TRUE);
	g_assert_cmpstr (get (fixture, "Type"), ==, "Directory");
}

static void
test_load_uri (Fixture *fixture, gconstpointer text)
{
	g_autoptr(GError) error = NULL;

	g_assert_false (gnome_ditem_edit_load_uri (fixture->editor, "file:///no/such.desktop", &error));
	g_assert_nonnull (error);
	g_assert_cmpstr (get (fixture, "Name"), ==, "Editor");
}

int
main (int argc, char **argv)
{
	GnomeProgram *program;

	g_setenv ("LANGUAGE", "en_US", TRUE);
	program = start_session ("ditem-edit", argc, argv);
	g_test_add ("/ditem-edit/changed-name", Fixture, ITEM, set_up, test_changed_name, tear_down);
	g_test_add ("/ditem-edit/removed-translation", Fixture, ITEM, set_up, test_removed_translation, tear_down);
	g_test_add ("/ditem-edit/added-current-language", Fixture, ITEM, set_up, test_added_current_language, tear_down);
	g_test_add ("/ditem-edit/icon", Fixture, ITEM, set_up, test_icon, tear_down);
	g_test_add ("/ditem-edit/clear", Fixture, ITEM, set_up, test_clear, tear_down);
	g_test_add ("/ditem-edit/entry-type", Fixture, ITEM, set_up, test_entry_type, tear_down);
	g_test_add ("/ditem-edit/load-uri", Fixture, ITEM, set_up, test_load_uri, tear_down);
	return end_session (program);
}
