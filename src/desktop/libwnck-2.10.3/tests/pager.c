#include "desktop.h"

static WnckScreen *screen;
static GtkWidget *toplevel;
static GtkWidget *pager;

static void
show_pager(void)
{
	toplevel = gtk_window_new(GTK_WINDOW_POPUP);
	pager = wnck_pager_new(screen);
	gtk_container_add(GTK_CONTAINER(toplevel), pager);
	gtk_widget_show_all(toplevel);
	desktop_settle();
}

static void
hide_pager(void)
{
	gtk_widget_destroy(toplevel);
	desktop_settle();
}

static GdkPixbuf *
picture(void)
{
	gtk_widget_queue_draw(pager);
	desktop_settle();
	return gdk_pixbuf_get_from_drawable(NULL, pager->window, NULL, 0, 0, 0, 0,
		pager->allocation.width, pager->allocation.height);
}

static void
test_window_outside(void)
{
	show_pager();
	GdkPixbuf *empty = picture();

	Window x = desktop_add_window("Outside", "Outside");
	XMoveWindow(desktop_display(), x, 5000, 5000);
	desktop_settle();
	GdkPixbuf *with_window = picture();
	GBytes *before = gdk_pixbuf_read_pixel_bytes(empty);
	GBytes *after = gdk_pixbuf_read_pixel_bytes(with_window);
	g_assert_true(g_bytes_equal(before, after));

	g_bytes_unref(before);
	g_bytes_unref(after);
	g_object_unref(empty);
	g_object_unref(with_window);
	desktop_clear();
	hide_pager();
}

static void
test_window_inside(void)
{
	show_pager();
	GdkPixbuf *empty = picture();
	desktop_add_window("Inside", "Inside");
	GdkPixbuf *with_window = picture();
	GBytes *before = gdk_pixbuf_read_pixel_bytes(empty);
	GBytes *after = gdk_pixbuf_read_pixel_bytes(with_window);
	g_assert_false(g_bytes_equal(before, after));

	g_bytes_unref(before);
	g_bytes_unref(after);
	g_object_unref(empty);
	g_object_unref(with_window);
	desktop_clear();
	hide_pager();
}

static gboolean
release(guint button, double x, double y)
{
	GdkEvent *event = gdk_event_new(GDK_BUTTON_RELEASE);
	event->button.window = g_object_ref(pager->window);
	event->button.button = button;
	event->button.time = 1;
	event->button.x = x;
	event->button.y = y;
	gboolean handled = gtk_widget_event(pager, event);
	gdk_event_free(event);
	return handled;
}

static void
test_click(void)
{
	show_pager();
	double y = pager->allocation.height / 2.0;
	double second = pager->allocation.width * 3 / 4.0;
	desktop_got_request("_NET_CURRENT_DESKTOP");

	g_assert_false(release(2, second, y));
	g_assert_false(release(1, -10, -10));
	g_assert_false(desktop_got_request("_NET_CURRENT_DESKTOP"));
	g_assert_true(release(1, second, y));
	g_assert_true(desktop_got_request("_NET_CURRENT_DESKTOP"));
	hide_pager();
}

static gboolean
has_layout(void)
{
	Atom type;
	int format;
	gulong count, rest;
	guchar *data = NULL;
	XGetWindowProperty(desktop_display(), DefaultRootWindow(desktop_display()),
		XInternAtom(desktop_display(), "_NET_DESKTOP_LAYOUT", False), 0, 4, False, XA_CARDINAL,
		&type, &format, &count, &rest, &data);
	if (data)
		XFree(data);
	return type == XA_CARDINAL && count == 4;
}

static void
test_layout(void)
{
	XDeleteProperty(desktop_display(), DefaultRootWindow(desktop_display()),
		XInternAtom(desktop_display(), "_NET_DESKTOP_LAYOUT", False));
	toplevel = gtk_window_new(GTK_WINDOW_POPUP);
	pager = wnck_pager_new(screen);
	wnck_pager_set_show_all(WNCK_PAGER(pager), FALSE);
	gtk_container_add(GTK_CONTAINER(toplevel), pager);
	gtk_widget_show_all(toplevel);
	desktop_settle();
	g_assert_false(has_layout());

	wnck_pager_set_show_all(WNCK_PAGER(pager), TRUE);
	desktop_settle();
	g_assert_true(has_layout());
	hide_pager();
}

static void
test_accessible(void)
{
	show_pager();
	AtkObject *accessible = gtk_widget_get_accessible(pager);
	g_assert_cmpint(atk_object_get_n_accessible_children(accessible), ==, 2);
	AtkObject *second = atk_object_ref_accessible_child(accessible, 1);
	gint x, y, width, height, only_width, only_height;
	atk_component_get_extents(ATK_COMPONENT(second), &x, &y, &width, &height, ATK_XY_SCREEN);
	g_assert_cmpint(width, >, 0);
	g_assert_true(atk_component_contains(ATK_COMPONENT(second), x, y, ATK_XY_SCREEN));
	g_assert_false(atk_component_contains(ATK_COMPONENT(second), x + 1, y + height + 5, ATK_XY_SCREEN));
	ATK_COMPONENT_GET_IFACE(second)->get_size(ATK_COMPONENT(second), &only_width, &only_height);
	g_assert_cmpint(only_width, ==, width);
	g_assert_cmpint(only_height, ==, height);
	g_object_unref(second);

	g_assert_cmpint(atk_selection_get_selection_count(ATK_SELECTION(accessible)), ==, 1);
	/* No workspace is active. */
	desktop_set_cardinal(None, "_NET_CURRENT_DESKTOP", 7);
	desktop_settle();
	g_assert_cmpint(atk_selection_get_selection_count(ATK_SELECTION(accessible)), ==, 0);
	g_assert_null(atk_selection_ref_selection(ATK_SELECTION(accessible), 0));
	desktop_set_cardinal(None, "_NET_CURRENT_DESKTOP", 0);
	hide_pager();
}

int
main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	/* Makes the widgets accessible. */
	g_setenv("GTK_MODULES", "gail", TRUE);
	screen = desktop_start(&argc, &argv);
	g_test_add_func("/pager/window-inside", test_window_inside);
	g_test_add_func("/pager/window-outside", test_window_outside);
	g_test_add_func("/pager/click", test_click);
	g_test_add_func("/pager/layout", test_layout);
	g_test_add_func("/pager/accessible", test_accessible);
	return g_test_run();
}
