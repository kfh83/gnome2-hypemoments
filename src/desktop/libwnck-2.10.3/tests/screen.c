#include "desktop.h"

static WnckScreen *screen;

static void
count(guint *counter)
{
	(*counter)++;
}

static void
test_last_window(void)
{
	Window x = desktop_add_window("Only", "Only");
	desktop_settle();
	g_assert_cmpuint(g_list_length(wnck_screen_get_windows(screen)), ==, 1);

	desktop_remove_window(x);
	desktop_settle();
	g_assert_null(wnck_screen_get_windows(screen));
}

static void
test_window_manager_gone(void)
{
	desktop_add_window("Stays", "Stays");
	desktop_settle();
	XDeleteProperty(desktop_display(), DefaultRootWindow(desktop_display()),
		XInternAtom(desktop_display(), "_NET_CLIENT_LIST", False));
	desktop_settle();
	g_assert_cmpuint(g_list_length(wnck_screen_get_windows(screen)), ==, 1);
	desktop_clear();
}

static void
test_workspace_count(void)
{
	desktop_set_cardinal(None, "_NET_NUMBER_OF_DESKTOPS", -1);
	desktop_settle();
	g_assert_cmpint(wnck_screen_get_workspace_count(screen), ==, 0);

	desktop_set_cardinal(None, "_NET_NUMBER_OF_DESKTOPS", 2);
	desktop_settle();
	g_assert_cmpint(wnck_screen_get_workspace_count(screen), ==, 2);
}

static void
test_viewport(void)
{
	const long width = gdk_screen_width();
	const long size[] = {2 * width, gdk_screen_height()};
	const long viewports[] = {-5, 5000, 5000, 0};
	desktop_set_cardinals(None, "_NET_DESKTOP_GEOMETRY", size, G_N_ELEMENTS(size));
	desktop_set_cardinals(None, "_NET_DESKTOP_VIEWPORT", viewports, G_N_ELEMENTS(viewports));
	desktop_settle();
	WnckWorkspace *first = wnck_screen_get_workspace(screen, 0);
	g_assert_cmpint(wnck_workspace_get_viewport_x(first), ==, 0);
	g_assert_cmpint(wnck_workspace_get_viewport_y(first), ==, 0);
	g_assert_cmpint(wnck_workspace_get_viewport_x(wnck_screen_get_workspace(screen, 1)), ==, width);

	XDeleteProperty(desktop_display(), DefaultRootWindow(desktop_display()),
		XInternAtom(desktop_display(), "_NET_DESKTOP_GEOMETRY", False));
	XDeleteProperty(desktop_display(), DefaultRootWindow(desktop_display()),
		XInternAtom(desktop_display(), "_NET_DESKTOP_VIEWPORT", False));
	desktop_settle();
}

static void
test_unchanged_name(void)
{
	guint changes = 0;
	WnckWorkspace *space = wnck_screen_get_workspace(screen, 0);
	gulong handler = g_signal_connect_swapped(space, "name_changed", G_CALLBACK(count), &changes);
	XChangeProperty(desktop_display(), DefaultRootWindow(desktop_display()),
		XInternAtom(desktop_display(), "_NET_DESKTOP_NAMES", False),
		XInternAtom(desktop_display(), "UTF8_STRING", False), 8, PropModeReplace, NULL, 0);
	desktop_settle();
	g_assert_cmpuint(changes, ==, 0);
	g_signal_handler_disconnect(space, handler);
}

/* The group takes its name from the only window left. */
static void
test_group_name(void)
{
	Window first = desktop_add_window("First", "Group");
	Window second = desktop_add_window("Second", "Group");
	desktop_settle();
	WnckClassGroup *group = wnck_window_get_class_group(wnck_window_get(first));
	g_assert_cmpstr(wnck_class_group_get_name(group), ==, "Group");

	desktop_remove_window(second);
	desktop_settle();
	g_assert_cmpstr(wnck_class_group_get_name(group), ==, "First");
	desktop_clear();
}

/* An icon set in the hints of a window that leads an application */
static void
test_leader_icon(void)
{
	Display *display = desktop_display();
	Window x = desktop_add_window("Leader", "Leader");
	desktop_settle();
	WnckApplication *app = wnck_application_get(x);
	guint changes = 0;
	wnck_application_get_icon(app);
	gulong handler = g_signal_connect_swapped(app, "icon_changed", G_CALLBACK(count), &changes);

	Pixmap pixmap = XCreatePixmap(display, x, 32, 32, DefaultDepth(display, DefaultScreen(display)));
	XWMHints hints = {.flags = IconPixmapHint, .icon_pixmap = pixmap};
	XSetWMHints(display, x, &hints);
	desktop_settle();
	g_assert_cmpuint(changes, >, 0);
	g_signal_handler_disconnect(app, handler);
	desktop_clear();
	XFreePixmap(display, pixmap);
}

int
main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	screen = desktop_start(&argc, &argv);
	g_test_add_func("/screen/last-window", test_last_window);
	g_test_add_func("/screen/window-manager-gone", test_window_manager_gone);
	g_test_add_func("/screen/workspace-count", test_workspace_count);
	g_test_add_func("/screen/viewport", test_viewport);
	g_test_add_func("/screen/unchanged-name", test_unchanged_name);
	g_test_add_func("/screen/group-name", test_group_name);
	g_test_add_func("/screen/leader-icon", test_leader_icon);
	return g_test_run();
}
