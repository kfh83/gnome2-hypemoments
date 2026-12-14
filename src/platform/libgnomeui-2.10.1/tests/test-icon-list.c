#include "session.h"

typedef struct {
	GtkWidget     *window;
	GnomeIconList *list;
	int            focus;
} Fixture;

static void
focus_cb (GnomeIconList *list, int position, int *focus)
{
	*focus = position;
}

static void
set_up (Fixture *fixture, gconstpointer data)
{
	fixture->focus = -1;
	fixture->window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	fixture->list = GNOME_ICON_LIST (gnome_icon_list_new (60, NULL, 0));
	gtk_window_set_default_size (GTK_WINDOW (fixture->window), 400, 300);
	gtk_container_add (GTK_CONTAINER (fixture->window), GTK_WIDGET (fixture->list));
	g_signal_connect (fixture->list, "focus_icon", G_CALLBACK (focus_cb), &fixture->focus);
	gtk_widget_show_all (fixture->window);
	run_pending ();
}

static void
tear_down (Fixture *fixture, gconstpointer data)
{
	gtk_widget_destroy (fixture->window);
}

static void
append (GnomeIconList *list, int count)
{
	GdkPixbuf *image = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 32, 32);
	int i;

	gdk_pixbuf_fill (image, 0);
	for (i = 0; i < count; i++) {
		g_autofree char *name = g_strdup_printf ("%d", i);

		gnome_icon_list_append_pixbuf (list, image, name, name);
	}
	g_object_unref (image);
}

static void
move (Fixture *fixture, int direction)
{
	g_signal_emit_by_name (fixture->list, "move_cursor", direction, TRUE);
}

/* The only selected icon, or -1 */
static int
selected (GnomeIconList *list)
{
	GList *selection = gnome_icon_list_get_selection (list);

	g_assert_cmpuint (g_list_length (selection), <=, 1);
	return selection ? GPOINTER_TO_INT (selection->data) : -1;
}

static void
test_move (Fixture *fixture, gconstpointer data)
{
	append (fixture->list, 3);
	gnome_icon_list_focus_icon (fixture->list, 0);
	move (fixture, GTK_DIR_RIGHT);
	g_assert_cmpint (fixture->focus, ==, 1);
	move (fixture, GTK_SCROLL_END);
	g_assert_cmpint (fixture->focus, ==, 2);
	g_assert_cmpint (selected (fixture->list), ==, 2);
	move (fixture, GTK_SCROLL_START);
	g_assert_cmpint (fixture->focus, ==, 0);
}

static void
test_move_empty (Fixture *fixture, gconstpointer data)
{
	static const int directions[] = { GTK_DIR_LEFT, GTK_DIR_RIGHT, GTK_DIR_UP, GTK_DIR_DOWN, GTK_SCROLL_START, GTK_SCROLL_END };
	guint i;

	for (i = 0; i < G_N_ELEMENTS (directions); i++)
		move (fixture, directions[i]);
	g_assert_cmpint (fixture->focus, ==, -1);
}

/* The focus stays on its icon when an icon before it goes or comes. */
static void
test_focus_kept (Fixture *fixture, gconstpointer data)
{
	GdkPixbuf *image;

	append (fixture->list, 4);
	gnome_icon_list_focus_icon (fixture->list, 2);
	gnome_icon_list_remove (fixture->list, 0);
	move (fixture, GTK_DIR_RIGHT);
	g_assert_cmpint (fixture->focus, ==, 2);

	image = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 32, 32);
	gnome_icon_list_insert_pixbuf (fixture->list, 0, image, "new", "new");
	g_object_unref (image);
	move (fixture, GTK_DIR_LEFT);
	g_assert_cmpint (fixture->focus, ==, 2);
}

static void
test_browse (Fixture *fixture, gconstpointer data)
{
	GdkPixbuf *image;

	gnome_icon_list_set_selection_mode (fixture->list, GTK_SELECTION_BROWSE);
	append (fixture->list, 1);
	g_assert_cmpint (selected (fixture->list), ==, 0);

	/* A new first icon gets the selection. */
	image = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 32, 32);
	gnome_icon_list_insert_pixbuf (fixture->list, 0, image, "new", "new");
	g_object_unref (image);
	g_assert_cmpint (selected (fixture->list), ==, 0);

	gnome_icon_list_remove (fixture->list, 0);
	g_assert_cmpint (selected (fixture->list), ==, 0);
	gnome_icon_list_remove (fixture->list, 0);
	g_assert_cmpint (selected (fixture->list), ==, -1);
}

/* Icons that were added while the list is frozen have no place yet. */
static void
test_frozen (Fixture *fixture, gconstpointer data)
{
	append (fixture->list, 1);
	gnome_icon_list_freeze (fixture->list);
	append (fixture->list, 100);
	g_assert_cmpint (gnome_icon_list_icon_is_visible (fixture->list, 100), ==, GTK_VISIBILITY_NONE);
	gnome_icon_list_moveto (fixture->list, 100, 1.0);
	gnome_icon_list_thaw (fixture->list);
	gnome_icon_list_moveto (fixture->list, 100, 1.0);
	g_assert_cmpint (gnome_icon_list_icon_is_visible (fixture->list, 100), ==, GTK_VISIBILITY_FULL);
}

static gboolean
refuse_cb (GnomeIconTextItem *item, gpointer data)
{
	return FALSE;
}

/* New text stays, unless the program refuses it. */
static void
test_edit (Fixture *fixture, gconstpointer data)
{
	GnomeIconTextItem *item;
	int position = 0;

	append (fixture->list, 1);
	run_pending ();
	item = gnome_icon_list_get_icon_text_item (fixture->list, 0);
	gnome_icon_text_item_start_editing (item);
	gtk_editable_insert_text (gnome_icon_text_item_get_editable (item), "new ", -1, &position);
	gnome_icon_text_item_stop_editing (item, TRUE);
	g_assert_cmpstr (gnome_icon_text_item_get_text (item), ==, "new 0");

	g_signal_connect (item, "text_changed", G_CALLBACK (refuse_cb), NULL);
	gnome_icon_text_item_start_editing (item);
	gtk_editable_delete_text (gnome_icon_text_item_get_editable (item), 0, -1);
	gnome_icon_text_item_stop_editing (item, TRUE);
	g_assert_cmpstr (gnome_icon_text_item_get_text (item), ==, "new 0");
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("test-icon-list", argc, argv);

	g_test_add ("/icon-list/move", Fixture, NULL, set_up, test_move, tear_down);
	g_test_add ("/icon-list/move-empty", Fixture, NULL, set_up, test_move_empty, tear_down);
	g_test_add ("/icon-list/focus-kept", Fixture, NULL, set_up, test_focus_kept, tear_down);
	g_test_add ("/icon-list/browse", Fixture, NULL, set_up, test_browse, tear_down);
	g_test_add ("/icon-list/frozen", Fixture, NULL, set_up, test_frozen, tear_down);
	g_test_add ("/icon-list/edit", Fixture, NULL, set_up, test_edit, tear_down);
	return end_session (program);
}
