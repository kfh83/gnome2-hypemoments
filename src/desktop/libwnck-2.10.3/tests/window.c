#include "desktop.h"

#include <X11/extensions/Xrender.h>

static void
test_fullscreen(void)
{
	Window x = desktop_add_window("Film", "Player");
	desktop_set_atoms(x, "_NET_WM_STATE", "_NET_WM_STATE_FULLSCREEN", NULL);
	desktop_settle();
	WnckWindow *window = wnck_window_get(x);
	g_assert_true(wnck_window_is_fullscreen(window));

	desktop_set_atoms(x, "_NET_WM_STATE", NULL);
	desktop_settle();
	g_assert_false(wnck_window_is_fullscreen(window));
	desktop_clear();
}

static void
test_actions(void)
{
	Window x = desktop_add_window("Editor", "Editor");
	/* libwnck has no name for the second one. */
	desktop_set_atoms(x, "_NET_WM_ALLOWED_ACTIONS", "_NET_WM_ACTION_MOVE", "_NET_WM_ACTION_ABOVE", NULL);
	desktop_settle();
	g_assert_cmpuint(wnck_window_get_actions(wnck_window_get(x)), ==, WNCK_WINDOW_ACTION_MOVE);
	desktop_clear();
}

static void
test_latin1(void)
{
	Window x = desktop_add_window("Coffee", "Caf\xe9");
	XChangeProperty(desktop_display(), x, XInternAtom(desktop_display(), "WM_CLIENT_LEADER", False), XA_WINDOW, 32,
		PropModeReplace, (const guchar *)&x, 1);
	XChangeProperty(desktop_display(), x, XInternAtom(desktop_display(), "SM_CLIENT_ID", False), XA_STRING, 8,
		PropModeReplace, (const guchar *)"id\xe9", 3);
	desktop_settle();
	WnckWindow *window = wnck_window_get(x);
	g_assert_cmpstr(wnck_class_group_get_res_class(wnck_window_get_class_group(window)), ==, "Caf\xc3\xa9");
	g_assert_cmpstr(wnck_window_get_session_id_utf8(window), ==, "id\xc3\xa9");
	desktop_clear();
}

static void
test_empty_property(void)
{
	Window x = desktop_add_window("Broken", "Broken");
	desktop_set_cardinals(x, "_NET_WM_DESKTOP", NULL, 0);
	desktop_settle();
	/* The same as without the property */
	g_assert_true(wnck_window_is_pinned(wnck_window_get(x)));
	desktop_clear();
}

static void
test_broken_icon(void)
{
	const long icon[] = {65536, 65536, 0};
	Window x = desktop_add_window("Broken", "Broken");
	desktop_set_cardinals(x, "_NET_WM_ICON", icon, G_N_ELEMENTS(icon));
	desktop_settle();
	WnckWindow *window = wnck_window_get(x);
	g_assert_nonnull(wnck_window_get_icon(window));
	g_assert_true(wnck_window_get_icon_is_fallback(window));
	desktop_clear();
}

static void
test_icon(void)
{
	long icon[2 + 32 * 32] = {32, 32};
	for (gsize i = 2; i < G_N_ELEMENTS(icon); i++)
		icon[i] = 0xff102030;
	Window x = desktop_add_window("Icon", "Icon");
	desktop_set_cardinals(x, "_NET_WM_ICON", icon, G_N_ELEMENTS(icon));
	desktop_settle();
	const guchar *pixel = gdk_pixbuf_get_pixels(wnck_window_get_icon(wnck_window_get(x)));
	g_assert_cmpmem(pixel, 4, "\x10\x20\x30\xff", 4);
	desktop_clear();
}

static void
test_resources(void)
{
	Display *display = desktop_display();
	Window x = desktop_add_window("Pictures", "Pictures");
	desktop_settle();
	WnckResourceUsage before, after;
	wnck_xid_read_resource_usage(gdk_display_get_default(), x, &before);

	Picture picture = XRenderCreatePicture(display, x,
		XRenderFindVisualFormat(display, DefaultVisual(display, DefaultScreen(display))), 0, NULL);
	XSync(display, False);
	wnck_xid_read_resource_usage(gdk_display_get_default(), x, &after);
	g_assert_cmpuint(after.n_pictures, ==, before.n_pictures + 1);
	g_assert_cmpuint(after.n_fonts, ==, before.n_fonts);
	XRenderFreePicture(display, picture);
	desktop_clear();
}

int
main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	desktop_start(&argc, &argv);
	g_test_add_func("/window/fullscreen", test_fullscreen);
	g_test_add_func("/window/actions", test_actions);
	g_test_add_func("/window/latin1", test_latin1);
	g_test_add_func("/window/empty-property", test_empty_property);
	g_test_add_func("/window/broken-icon", test_broken_icon);
	g_test_add_func("/window/icon", test_icon);
	g_test_add_func("/window/resources", test_resources);
	return g_test_run();
}
