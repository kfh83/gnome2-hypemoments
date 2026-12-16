#include "desktop.h"

static WnckScreen *screen;
static GtkWidget *toplevel;
static GtkWidget *tasklist;

static void
show_tasklist(WnckTasklistGroupingType grouping)
{
	toplevel = gtk_window_new(GTK_WINDOW_POPUP);
	gtk_window_set_default_size(GTK_WINDOW(toplevel), 600, 48);
	tasklist = wnck_tasklist_new(screen);
	wnck_tasklist_set_grouping(WNCK_TASKLIST(tasklist), grouping);
	gtk_container_add(GTK_CONTAINER(toplevel), tasklist);
	gtk_widget_show_all(toplevel);
	desktop_settle();
}

static void
hide_tasklist(void)
{
	gtk_widget_destroy(toplevel);
	desktop_clear();
}

typedef struct {
	const char *text;
	GtkWidget *button;
} Search;

static void
match_button(GtkWidget *button, gpointer data)
{
	Search *search = data;
	GList *children = gtk_container_get_children(GTK_CONTAINER(GTK_BIN(button)->child));
	const char *text = gtk_label_get_text(GTK_LABEL(g_list_last(children)->data));

	if (gtk_widget_get_child_visible(button) && g_str_equal(text, search->text))
		search->button = button;
	g_list_free(children);
}

/* Returns the visible button with this text, or NULL. */
static GtkWidget *
find_button(const char *text)
{
	Search search = {.text = text};
	gtk_container_foreach(GTK_CONTAINER(tasklist), match_button, &search);
	return search.button;
}

static void
test_pinned(void)
{
	Window x = desktop_add_window("Elsewhere", "Elsewhere");
	desktop_set_cardinal(x, "_NET_WM_DESKTOP", 1);
	show_tasklist(WNCK_TASKLIST_NEVER_GROUP);
	g_assert_null(find_button("Elsewhere"));

	desktop_set_cardinal(x, "_NET_WM_DESKTOP", 0xffffffff);
	desktop_settle();
	g_assert_nonnull(find_button("Elsewhere"));
	hide_tasklist();
}

static void
test_shaded(void)
{
	Window x = desktop_add_window("Rolled", "Rolled");
	show_tasklist(WNCK_TASKLIST_NEVER_GROUP);
	desktop_set_atoms(x, "_NET_WM_STATE", "_NET_WM_STATE_SHADED", NULL);
	desktop_settle();
	g_assert_nonnull(find_button("=Rolled="));

	desktop_set_atoms(x, "_NET_WM_STATE", NULL);
	desktop_settle();
	g_assert_nonnull(find_button("Rolled"));
	hide_tasklist();
}

static void
test_group_button(void)
{
	Window x = desktop_add_window("One", "Group");
	desktop_add_window("Two", "Group");
	show_tasklist(WNCK_TASKLIST_ALWAYS_GROUP);
	desktop_set_active(x);
	desktop_settle();
	GtkWidget *button = find_button("Group (2)");
	g_assert_nonnull(button);
	g_assert_true(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button)));

	desktop_set_active(None);
	desktop_settle();
	g_assert_false(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button)));
	hide_tasklist();
}

static void
right_click(GtkWidget *button)
{
	GdkEvent *event = gdk_event_new(GDK_BUTTON_PRESS);
	event->button.window = g_object_ref(button->window);
	event->button.button = 3;
	event->button.time = GDK_CURRENT_TIME;
	gtk_widget_event(button, event);
	gdk_event_free(event);
	desktop_settle();
}

static guint
toplevel_count(void)
{
	GList *toplevels = gtk_window_list_toplevels();
	guint count = g_list_length(toplevels);
	g_list_free(toplevels);
	return count;
}

/* A window menu ends with the next one, or with the tasklist. */
static void
test_menus(void)
{
	desktop_add_window("One", "Group");
	desktop_add_window("Two", "Group");
	desktop_settle();
	guint without_menu = toplevel_count();
	show_tasklist(WNCK_TASKLIST_NEVER_GROUP);
	right_click(find_button("One"));
	guint with_menu = toplevel_count();
	right_click(find_button("One"));
	g_assert_cmpuint(toplevel_count(), ==, with_menu);

	wnck_tasklist_set_grouping(WNCK_TASKLIST(tasklist), WNCK_TASKLIST_ALWAYS_GROUP);
	desktop_settle();
	right_click(find_button("Group (2)"));
	right_click(find_button("Group (2)"));
	hide_tasklist();
	g_assert_cmpuint(toplevel_count(), ==, without_menu);
}

/* Buttons on a single-row panel keep a bounded, consistent width instead of
 * ballooning to 250 chars or miscalculating 2 rows from DEFAULT_HEIGHT=48. */
static void
test_button_sizing(void)
{
	const char *long_title =
		"Very Long Browser Window Title That Used To Stretch Task Buttons Across The Entire Panel Width";
	desktop_add_window("A", "ShortApp");
	desktop_add_window(long_title, "LongApp");

	toplevel = gtk_window_new(GTK_WINDOW_POPUP);
	gtk_window_set_default_size(GTK_WINDOW(toplevel), 1000, 24);
	tasklist = wnck_tasklist_new(screen);
	wnck_tasklist_set_grouping(WNCK_TASKLIST(tasklist), WNCK_TASKLIST_NEVER_GROUP);
	gtk_widget_set_size_request(tasklist, -1, 24);
	gtk_container_add(GTK_CONTAINER(toplevel), tasklist);
	gtk_widget_show_all(toplevel);
	desktop_settle();

	GtkWidget *btn_short = find_button("A");
	GtkWidget *btn_long = find_button(long_title);
	g_assert_nonnull(btn_short);
	g_assert_nonnull(btn_long);

	/* Both buttons must have the same reasonable width (not stretched to 500px each). */
	g_assert_cmpint(btn_short->allocation.width, ==, btn_long->allocation.width);
	g_assert_cmpint(btn_short->allocation.width, >=, 120);
	g_assert_cmpint(btn_short->allocation.width, <=, 300);

	/* Size hints for 2 windows on a 24px single-row panel must ask for 2 columns, not 1. */
	int len = 0;
	const int *hints = wnck_tasklist_get_size_hint_list(WNCK_TASKLIST(tasklist), &len);
	g_assert_cmpint(len, >=, 2);
	g_assert_cmpint(hints[0], ==, btn_short->allocation.width * 2);

	hide_tasklist();
}

int
main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	screen = desktop_start(&argc, &argv);
	g_test_add_func("/tasklist/pinned", test_pinned);
	g_test_add_func("/tasklist/shaded", test_shaded);
	g_test_add_func("/tasklist/group-button", test_group_button);
	g_test_add_func("/tasklist/menus", test_menus);
	g_test_add_func("/tasklist/button-sizing", test_button_sizing);
	return g_test_run();
}
