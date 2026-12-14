/* Shows most widgets of GTK in one theme after the other, in one process.
 *
 * draw-themes <folder> <theme>... prints each theme with the type that draws a button, and saves a picture of each theme in
 * the folder. */
#include <gtk/gtk.h>

static void
add (GtkWidget *box, GtkWidget *widget)
{
	gtk_box_pack_start (GTK_BOX (box), widget, FALSE, FALSE, 0);
}

/* Adds a widget that is in a state. */
static void
add_in_state (GtkWidget *box, GtkWidget *widget, GtkStateType state)
{
	add (box, widget);
	if (state == GTK_STATE_INSENSITIVE)
		gtk_widget_set_sensitive (widget, FALSE);
	else
		gtk_widget_set_state (widget, state);
}

static GtkWidget *
new_buttons (void)
{
	GtkWidget *box = gtk_vbox_new (FALSE, 3);
	GtkWidget *toggle = gtk_toggle_button_new_with_label ("Toggle");
	GtkWidget *check = gtk_check_button_new_with_label ("Check");
	GtkWidget *mixed = gtk_check_button_new_with_label ("Mixed");
	GtkWidget *option = gtk_option_menu_new ();
	GtkWidget *menu = gtk_menu_new ();
	GtkWidget *radio;
	GtkWidget *focused = gtk_button_new_with_label ("Focused");
	GtkStateType state;

	for (state = GTK_STATE_NORMAL; state <= GTK_STATE_INSENSITIVE; state++) {
		add_in_state (box, gtk_button_new_with_label ("Button"), state);
		add_in_state (box, gtk_check_button_new_with_label ("Check"), state);
		add_in_state (box, gtk_radio_button_new_with_label (NULL, "Radio"), state);
	}
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (toggle), TRUE);
	add (box, toggle);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (check), TRUE);
	add (box, check);
	gtk_toggle_button_set_inconsistent (GTK_TOGGLE_BUTTON (mixed), TRUE);
	add (box, mixed);
	radio = gtk_radio_button_new_with_label (NULL, "Radio");
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (radio), TRUE);
	add (box, radio);

	gtk_menu_shell_append (GTK_MENU_SHELL (menu), gtk_menu_item_new_with_label ("Option"));
	gtk_option_menu_set_menu (GTK_OPTION_MENU (option), menu);
	gtk_option_menu_set_history (GTK_OPTION_MENU (option), 0);
	add (box, option);

	add (box, focused);
	g_signal_connect (focused, "map", G_CALLBACK (gtk_widget_grab_focus), NULL);
	return box;
}

static GtkWidget *
new_entries (void)
{
	GtkWidget *box = gtk_vbox_new (FALSE, 3);
	GtkWidget *entry = gtk_entry_new ();
	GtkWidget *combo = gtk_combo_box_new_text ();
	GtkWidget *combo_entry = gtk_combo_box_entry_new_text ();
	GtkWidget *old_combo = gtk_combo_new ();
	GtkWidget *progress;
	GtkWidget *scale;
	GtkWidget *scales = gtk_hbox_new (FALSE, 3);
	int i;

	gtk_entry_set_text (GTK_ENTRY (entry), "Entry");
	add (box, entry);
	add_in_state (box, gtk_entry_new (), GTK_STATE_INSENSITIVE);
	add (box, gtk_spin_button_new_with_range (0, 10, 1));
	gtk_combo_box_append_text (GTK_COMBO_BOX (combo), "Combo");
	gtk_combo_box_set_active (GTK_COMBO_BOX (combo), 0);
	add (box, combo);
	add (box, combo_entry);
	add (box, old_combo);
	for (i = 0; i <= GTK_PROGRESS_TOP_TO_BOTTOM; i++) {
		progress = gtk_progress_bar_new ();
		gtk_progress_bar_set_fraction (GTK_PROGRESS_BAR (progress), 0.6);
		gtk_progress_bar_set_orientation (GTK_PROGRESS_BAR (progress), i);
		gtk_widget_set_size_request (progress, 20, i < GTK_PROGRESS_BOTTOM_TO_TOP ? 20 : 40);
		add (box, progress);
	}
	for (i = 0; i < 2; i++) {
		scale = gtk_hscale_new_with_range (0, 10, 1);
		gtk_range_set_value (GTK_RANGE (scale), 4);
		gtk_widget_set_sensitive (scale, i == 0);
		add (box, scale);
		scale = gtk_vscale_new_with_range (0, 10, 1);
		gtk_range_set_value (GTK_RANGE (scale), 4);
		gtk_range_set_inverted (GTK_RANGE (scale), i == 0);
		gtk_widget_set_size_request (scale, -1, 60);
		add (scales, scale);
	}
	add (box, scales);
	return box;
}

static GtkWidget *
new_list (void)
{
	GtkListStore *store = gtk_list_store_new (2, G_TYPE_STRING, G_TYPE_STRING);
	GtkWidget *view = gtk_tree_view_new_with_model (GTK_TREE_MODEL (store));
	GtkWidget *scrolled = gtk_scrolled_window_new (NULL, NULL);
	GtkTreeIter row;
	int i;

	for (i = 0; i < 20; i++)
		gtk_list_store_insert_with_values (store, &row, -1, 0, "A long first column", 1, "A long second column", -1);
	for (i = 0; i < 2; i++)
		gtk_tree_view_insert_column_with_attributes (GTK_TREE_VIEW (view), -1, i ? "Second" : "First",
			gtk_cell_renderer_text_new (), "text", i, NULL);
	gtk_tree_view_set_rules_hint (GTK_TREE_VIEW (view), TRUE);
	gtk_tree_view_column_set_sort_indicator (gtk_tree_view_get_column (GTK_TREE_VIEW (view), 0), TRUE);
	gtk_tree_selection_select_iter (gtk_tree_view_get_selection (GTK_TREE_VIEW (view)), &row);
	g_object_unref (store);

	gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (scrolled), GTK_SHADOW_IN);
	gtk_container_add (GTK_CONTAINER (scrolled), view);
	gtk_widget_set_size_request (scrolled, 180, 70);
	return scrolled;
}

static GtkWidget *
new_containers (void)
{
	GtkWidget *box = gtk_vbox_new (FALSE, 3);
	GtkWidget *paned;
	GtkWidget *handle = gtk_handle_box_new ();
	GtkWidget *toolbar = gtk_toolbar_new ();
	GtkToolItem *item = gtk_tool_button_new_from_stock (GTK_STOCK_OPEN);
	int i, j;

	gtk_toolbar_insert (GTK_TOOLBAR (toolbar), item, -1);
	gtk_toolbar_insert (GTK_TOOLBAR (toolbar), gtk_separator_tool_item_new (), -1);
	gtk_container_add (GTK_CONTAINER (handle), toolbar);
	add (box, handle);
	for (i = 0; i <= GTK_POS_BOTTOM; i++) {
		GtkWidget *notebook = gtk_notebook_new ();

		for (j = 0; j < 3; j++)
			gtk_notebook_append_page (GTK_NOTEBOOK (notebook), gtk_label_new ("Page"), gtk_label_new ("Tab"));
		gtk_notebook_set_tab_pos (GTK_NOTEBOOK (notebook), i);
		gtk_notebook_set_current_page (GTK_NOTEBOOK (notebook), 1);
		add (box, notebook);
	}
	for (i = GTK_SHADOW_NONE; i <= GTK_SHADOW_ETCHED_OUT; i++) {
		GtkWidget *frame = gtk_frame_new ("Frame");

		gtk_frame_set_shadow_type (GTK_FRAME (frame), i);
		add (box, frame);
	}
	for (i = 0; i < 2; i++) {
		paned = i ? gtk_hpaned_new () : gtk_vpaned_new ();
		gtk_paned_add1 (GTK_PANED (paned), gtk_label_new ("1"));
		gtk_paned_add2 (GTK_PANED (paned), gtk_label_new ("2"));
		add (box, paned);
	}
	add (box, gtk_expander_new ("Expander"));
	add (box, gtk_hseparator_new ());
	add (box, new_list ());
	return box;
}

static GtkWidget *
new_arrows (void)
{
	GtkWidget *box = gtk_hbox_new (FALSE, 3);
	GtkStateType state;
	int type;

	for (type = GTK_ARROW_UP; type <= GTK_ARROW_NONE; type++)
		for (state = GTK_STATE_NORMAL; state <= GTK_STATE_INSENSITIVE; state += GTK_STATE_INSENSITIVE)
			add_in_state (box, gtk_arrow_new (type, GTK_SHADOW_OUT), state);
	return box;
}

static GtkWidget *
new_menu_bar (void)
{
	GtkWidget *bar = gtk_menu_bar_new ();
	GtkWidget *item;
	int i;

	for (i = 0; i < 3; i++) {
		item = gtk_menu_item_new_with_label ("Menu");
		gtk_menu_item_set_submenu (GTK_MENU_ITEM (item), gtk_menu_new ());
		gtk_menu_shell_append (GTK_MENU_SHELL (bar), item);
		if (i == 1)
			gtk_widget_set_state (item, GTK_STATE_PRELIGHT);
	}
	return bar;
}

/* A menu that isn't popped up, so it doesn't grab the mouse */
static GtkWidget *
new_menu (void)
{
	GtkWidget *menu = gtk_menu_new ();
	GtkWidget *item;
	int i;

	for (i = 0; i < 2; i++) {
		item = gtk_check_menu_item_new_with_label ("Check");
		gtk_check_menu_item_set_active (GTK_CHECK_MENU_ITEM (item), TRUE);
		gtk_check_menu_item_set_draw_as_radio (GTK_CHECK_MENU_ITEM (item), i);
		gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);
	}
	gtk_menu_shell_append (GTK_MENU_SHELL (menu), gtk_separator_menu_item_new ());
	gtk_menu_shell_append (GTK_MENU_SHELL (menu), gtk_tearoff_menu_item_new ());
	item = gtk_menu_item_new_with_label ("Submenu");
	gtk_menu_item_set_submenu (GTK_MENU_ITEM (item), gtk_menu_new ());
	gtk_menu_shell_append (GTK_MENU_SHELL (menu), item);
	gtk_widget_set_state (item, GTK_STATE_PRELIGHT);
	gtk_widget_show_all (menu);
	return menu;
}

static gboolean
quit (gpointer data)
{
	gtk_main_quit ();
	return FALSE;
}

static void
save_picture (GdkWindow *window, const char *folder, const char *theme)
{
	g_autofree char *file = g_strconcat (folder, "/", theme, ".png", NULL);
	GdkPixbuf *picture;
	GError *error = NULL;
	int width, height;

	gdk_drawable_get_size (window, &width, &height);
	picture = gdk_pixbuf_get_from_drawable (NULL, window, NULL, 0, 0, 0, 0, width, height);
	if (!gdk_pixbuf_save (picture, file, "png", &error, NULL))
		g_error ("%s", error->message);
	g_object_unref (picture);
}

int
main (int argc, char **argv)
{
	int i;

	gtk_init (&argc, &argv);
	if (argc < 3)
		return 2;

	for (i = 2; i < argc; i++) {
		GtkWidget *window, *box, *columns, *button, *menu;

		gtk_settings_set_string_property (gtk_settings_get_default (), "gtk-theme-name", argv[i], "draw-themes");

		window = gtk_window_new (GTK_WINDOW_POPUP);
		gtk_window_set_default_size (GTK_WINDOW (window), 620, 700);
		box = gtk_vbox_new (FALSE, 3);
		gtk_container_add (GTK_CONTAINER (window), box);
		add (box, new_menu_bar ());
		columns = gtk_hbox_new (FALSE, 6);
		add (box, columns);
		add (columns, new_buttons ());
		add (columns, new_entries ());
		add (columns, new_containers ());
		add (box, new_arrows ());
		button = gtk_button_new_with_label ("Default");
		gtk_widget_set_can_default (button, TRUE);
		add (box, button);
		gtk_widget_grab_default (button);
		gtk_widget_show_all (window);

		menu = new_menu ();
		gtk_widget_show (gtk_widget_get_toplevel (menu));

		g_timeout_add (150, quit, NULL);
		gtk_main ();
		g_print ("%s %s\n", argv[i], G_OBJECT_TYPE_NAME (gtk_widget_get_style (button)));
		save_picture (gtk_widget_get_window (window), argv[1], argv[i]);
		gtk_widget_destroy (menu);
		gtk_widget_destroy (window);
	}
	return 0;
}
