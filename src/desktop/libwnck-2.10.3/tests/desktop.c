#include "desktop.h"

#include <stdarg.h>

static Display *display;
static GArray *windows;

static Window
target(Window window)
{
	return window != None ? window : DefaultRootWindow(display);
}

static Atom
atom(const char *name)
{
	return XInternAtom(display, name, False);
}

static void
set_property(Window window, const char *property, Atom type, const void *values, gint32 count)
{
	XChangeProperty(display, target(window), atom(property), type, 32, PropModeReplace, values, count);
}

static void
update_client_list(void)
{
	set_property(None, "_NET_CLIENT_LIST", XA_WINDOW, windows->data, windows->len);
	set_property(None, "_NET_CLIENT_LIST_STACKING", XA_WINDOW, windows->data, windows->len);
}

WnckScreen *
desktop_start(int *argc, char ***argv)
{
	gtk_init(argc, argv);
	display = XOpenDisplay(NULL);
	g_assert_nonnull(display);
	windows = g_array_new(FALSE, FALSE, sizeof(Window));

	XSelectInput(display, DefaultRootWindow(display), SubstructureNotifyMask);
	Window check = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 1, 1, 0, 0, 0);
	set_property(None, "_NET_SUPPORTING_WM_CHECK", XA_WINDOW, &check, 1);
	set_property(check, "_NET_SUPPORTING_WM_CHECK", XA_WINDOW, &check, 1);
	desktop_set_atoms(None, "_NET_SUPPORTED", "_NET_WM_STATE_HIDDEN", NULL);
	desktop_set_cardinal(None, "_NET_NUMBER_OF_DESKTOPS", 2);
	desktop_set_cardinal(None, "_NET_CURRENT_DESKTOP", 0);
	update_client_list();
	XSync(display, False);

	WnckScreen *screen = wnck_screen_get_default();
	wnck_screen_force_update(screen);
	return screen;
}

void
desktop_settle(void)
{
	XSync(display, False);
	for (gsize i = 0; i < 3; i++) {
		gdk_display_sync(gdk_display_get_default());
		while (gtk_events_pending())
			gtk_main_iteration();
	}
	XSync(display, False);
}

Display *
desktop_display(void)
{
	return display;
}

Window
desktop_add_window(const char *title, const char *res_class)
{
	Window window = XCreateSimpleWindow(display, DefaultRootWindow(display), 10, 10, 300, 200, 0, 0, 0);
	XClassHint hint = {.res_name = (char *)"program", .res_class = (char *)res_class};
	XSetClassHint(display, window, &hint);
	XChangeProperty(display, window, atom("_NET_WM_NAME"), atom("UTF8_STRING"), 8, PropModeReplace,
		(const guchar *)title, (gint32)strlen(title));
	desktop_set_cardinal(window, "_NET_WM_DESKTOP", 0);

	g_array_append_val(windows, window);
	update_client_list();
	return window;
}

void
desktop_remove_window(Window window)
{
	for (guint i = 0; i < windows->len; i++) {
		if (g_array_index(windows, Window, i) == window) {
			g_array_remove_index(windows, i);
			break;
		}
	}
	update_client_list();
	XDestroyWindow(display, window);
}

void
desktop_clear(void)
{
	while (windows->len > 0)
		desktop_remove_window(g_array_index(windows, Window, 0));
	desktop_set_active(None);
	desktop_settle();
}

void
desktop_set_cardinals(Window window, const char *property, const long *values, gint32 count)
{
	set_property(window, property, XA_CARDINAL, values, count);
}

void
desktop_set_cardinal(Window window, const char *property, long value)
{
	desktop_set_cardinals(window, property, &value, 1);
}

void
desktop_set_atoms(Window window, const char *property, ...)
{
	Atom atoms[8];
	gint32 count = 0;
	va_list names;

	va_start(names, property);
	for (const char *name; (name = va_arg(names, const char *)) != NULL;) {
		g_assert_cmpuint((gsize)count, <, G_N_ELEMENTS(atoms));
		atoms[count++] = atom(name);
	}
	va_end(names);
	set_property(window, property, XA_ATOM, atoms, count);
}

void
desktop_set_active(Window window)
{
	set_property(None, "_NET_ACTIVE_WINDOW", XA_WINDOW, &window, 1);
}

gboolean
desktop_got_request(const char *message)
{
	gboolean found = FALSE;
	XEvent event;

	gdk_display_sync(gdk_display_get_default());
	XSync(display, False);
	while (XPending(display) > 0) {
		XNextEvent(display, &event);
		if (event.type == ClientMessage && event.xclient.message_type == atom(message))
			found = TRUE;
	}
	return found;
}
