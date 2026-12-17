#include <config.h>
#include <glib.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define WAIT_MICROSECONDS (10 * G_USEC_PER_SEC)

typedef struct {
	GPid pid;
	gint32 error_fd;
	Display *display;
} Wm;

static gboolean
wm_check_is_set (Display *display)
{
	Atom check = XInternAtom (display, "_NET_SUPPORTING_WM_CHECK", False);
	Atom type;
	int format; /* the types XGetWindowProperty writes */
	unsigned long n_items, bytes_after;
	unsigned char *data = NULL;
	gboolean set;

	if (XGetWindowProperty (display, DefaultRootWindow (display), check, 0, 1, False, XA_WINDOW, &type, &format,
	                        &n_items, &bytes_after, &data) != Success)
		return FALSE;
	set = type == XA_WINDOW && n_items == 1;
	if (data)
		XFree (data);
	return set;
}

static char *wm_stop (Wm *wm);

/* Starts Metacity with an optional extra environment and waits until it manages the screen. */
static void
wm_start_env (Wm *wm, char **envp)
{
	const char *argv[] = { METACITY_PATH, NULL };
	gint error_fd;
	gint64 end;

	g_assert_true (g_spawn_async_with_pipes (NULL, (char **) argv, envp, G_SPAWN_DO_NOT_REAP_CHILD, NULL, NULL,
	                                         &wm->pid, NULL, NULL, &error_fd, NULL));
	wm->error_fd = error_fd;
	wm->display = XOpenDisplay (NULL);
	g_assert_nonnull (wm->display);

	end = g_get_monotonic_time () + WAIT_MICROSECONDS;
	while (!wm_check_is_set (wm->display)) {
		if (g_get_monotonic_time () >= end) {
			g_autofree char *errors = wm_stop (wm);
			g_error ("Metacity didn't manage the screen. It wrote:\n%s", errors);
		}
		g_usleep (10000);
	}
}

/* Starts Metacity and waits until it manages the screen. */
static void
wm_start (Wm *wm)
{
	wm_start_env (wm, NULL);
}

/* Stops Metacity and returns what it wrote to its error output. */
static char *
wm_stop (Wm *wm)
{
	GString *errors = g_string_new (NULL);
	char buffer[4096];
	ssize_t length;
	gint status;

	XCloseDisplay (wm->display);
	g_assert_cmpint (kill (wm->pid, SIGTERM), ==, 0);
	g_assert_cmpint (waitpid (wm->pid, &status, 0), ==, wm->pid);
	g_spawn_close_pid (wm->pid);
	while ((length = read (wm->error_fd, buffer, sizeof buffer)) > 0)
		g_string_append_len (errors, buffer, length);
	close (wm->error_fd);

	return g_string_free (errors, FALSE);
}

static Window
map_window (Display *display, gboolean override_redirect)
{
	XSetWindowAttributes attributes = { .override_redirect = override_redirect };
	Window window = XCreateWindow (display, DefaultRootWindow (display), 10, 10, 100, 100, 0, CopyFromParent,
	                               InputOutput, CopyFromParent, CWOverrideRedirect, &attributes);

	XMapWindow (display, window);
	XSync (display, False);
	return window;
}

static Window
parent_of (Display *display, Window window)
{
	Window root, parent, *children = NULL;
	unsigned int n_children;

	g_assert_true (XQueryTree (display, window, &root, &parent, &children, &n_children));
	if (children)
		XFree (children);
	return parent;
}

static void
wait_until_framed (Display *display, Window window)
{
	gint64 end = g_get_monotonic_time () + WAIT_MICROSECONDS;

	while (parent_of (display, window) == DefaultRootWindow (display)) {
		g_assert_cmpint (g_get_monotonic_time (), <, end);
		g_usleep (10000);
	}
}

static void
test_frames_normal_window (void)
{
	Wm wm;

	wm_start (&wm);
	wait_until_framed (wm.display, map_window (wm.display, FALSE));
	g_free (wm_stop (&wm));
}

static void
test_leaves_override_redirect_window_alone (void)
{
	Wm wm;
	Window alone;

	wm_start (&wm);
	alone = map_window (wm.display, TRUE);
	/* Metacity handles events in order, so once the later window has its frame, it has seen the first one. */
	wait_until_framed (wm.display, map_window (wm.display, FALSE));
	g_assert_true (parent_of (wm.display, alone) == DefaultRootWindow (wm.display));
	g_free (wm_stop (&wm));
}

static void
test_close_and_reopen_window (void)
{
	Wm wm;
	Window first, second, third;
	XEvent ev;

	wm_start (&wm);

	first = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, first);
	XUnmapWindow (wm.display, first);
	XDestroyWindow (wm.display, first);
	XSync (wm.display, False);

	second = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, second);

	memset (&ev, 0, sizeof (ev));
	ev.xclient.type = ClientMessage;
	ev.xclient.window = second;
	ev.xclient.message_type = XInternAtom (wm.display, "_NET_ACTIVE_WINDOW", False);
	ev.xclient.format = 32;
	ev.xclient.data.l[0] = 1;
	ev.xclient.data.l[1] = CurrentTime;
	XSendEvent (wm.display, DefaultRootWindow (wm.display), False,
	            SubstructureRedirectMask | SubstructureNotifyMask, &ev);
	XSync (wm.display, False);

	XUnmapWindow (wm.display, second);
	XDestroyWindow (wm.display, second);
	XSync (wm.display, False);

	third = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, third);
	g_free (wm_stop (&wm));
}

static void
set_accessibility (const char *value)
{
	const char *argv[] = { g_getenv ("TEST_GCONFTOOL"), "--type", "bool", "--set",
	                       "/desktop/gnome/interface/accessibility", value, NULL };
	gint status;

	g_assert_true (g_spawn_sync (NULL, (char **) argv, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL, &status, NULL));
	g_assert_true (g_spawn_check_wait_status (status, NULL));
}

/* A module may be missing, but one that is found must also load. */
static void
test_accessibility_modules_load_when_found (void)
{
	Wm wm;
	g_autofree char *errors = NULL;

	set_accessibility ("true");
	wm_start (&wm);
	errors = wm_stop (&wm);
	set_accessibility ("false");

	g_assert_null (strstr (errors, "failed to load module"));
}

static gboolean
window_has_atom_in_prop (Display *display, Window window, Atom prop, Atom target)
{
	Atom type;
	int format;
	unsigned long n_items, bytes_after, i;
	unsigned char *data = NULL;
	gboolean found = FALSE;

	if (XGetWindowProperty (display, window, prop, 0, 1024, False, XA_ATOM, &type, &format,
	                        &n_items, &bytes_after, &data) != Success)
		return FALSE;

	if (type == XA_ATOM && format == 32 && data != NULL) {
		Atom *atoms = (Atom *) data;
		for (i = 0; i < n_items; ++i) {
			if (atoms[i] == target) {
				found = TRUE;
				break;
			}
		}
	}
	if (data)
		XFree (data);
	return found;
}

static void
wait_for_atom_in_prop (Display *display, Window window, Atom prop, Atom target, gboolean present)
{
	gint64 end = g_get_monotonic_time () + WAIT_MICROSECONDS;

	while (window_has_atom_in_prop (display, window, prop, target) != present) {
		g_assert_cmpint (g_get_monotonic_time (), <, end);
		g_usleep (10000);
	}
}

static gboolean
get_window_root_geometry (Display *display, Window window, int *x, int *y, int *width, int *height)
{
	Window root, child;
	int wx, wy;
	unsigned int w, h, border, depth;

	if (!XGetGeometry (display, window, &root, &wx, &wy, &w, &h, &border, &depth))
		return FALSE;
	if (!XTranslateCoordinates (display, window, DefaultRootWindow (display), 0, 0, x, y, &child))
		return FALSE;
	*width = (int) w;
	*height = (int) h;
	return TRUE;
}

static void
wait_for_window_geometry (Display *display, Window window, int exp_x, int exp_y, int exp_w, int exp_h)
{
	gint64 end = g_get_monotonic_time () + WAIT_MICROSECONDS;
	int x = 0, y = 0, w = 0, h = 0;

	while (g_get_monotonic_time () < end) {
		if (get_window_root_geometry (display, window, &x, &y, &w, &h) &&
		    x == exp_x && y == exp_y && w == exp_w && h == exp_h)
			return;
		g_usleep (10000);
	}

	g_error ("Window 0x%lx geometry stayed %d,%d %dx%d (expected %d,%d %dx%d)",
	         window, x, y, w, h, exp_x, exp_y, exp_w, exp_h);
}

static Window
get_active_window (Display *display)
{
	Atom active_atom = XInternAtom (display, "_NET_ACTIVE_WINDOW", False);
	Atom type;
	int format;
	unsigned long n_items, bytes_after;
	unsigned char *data = NULL;
	Window active = None;

	if (XGetWindowProperty (display, DefaultRootWindow (display), active_atom, 0, 1, False, XA_WINDOW,
	                        &type, &format, &n_items, &bytes_after, &data) == Success &&
	    type == XA_WINDOW && format == 32 && n_items == 1 && data != NULL) {
		active = *(Window *) data;
	}
	if (data)
		XFree (data);
	return active;
}

static void
wait_for_active_window (Display *display, Window expected)
{
	gint64 end = g_get_monotonic_time () + WAIT_MICROSECONDS;
	Window active = None;

	while (g_get_monotonic_time () < end) {
		active = get_active_window (display);
		if (active == expected)
			return;
		g_usleep (10000);
	}

	g_error ("Active window stayed 0x%lx (expected 0x%lx)", active, expected);
}

static gboolean
client_list_contains (Display *display, Window window)
{
	Atom list_atom = XInternAtom (display, "_NET_CLIENT_LIST", False);
	Atom type;
	int format;
	unsigned long n_items, bytes_after, i;
	unsigned char *data = NULL;
	gboolean found = FALSE;

	if (XGetWindowProperty (display, DefaultRootWindow (display), list_atom, 0, 1024, False, XA_WINDOW,
	                        &type, &format, &n_items, &bytes_after, &data) == Success &&
	    type == XA_WINDOW && format == 32 && data != NULL) {
		Window *windows = (Window *) data;
		for (i = 0; i < n_items; ++i) {
			if (windows[i] == window) {
				found = TRUE;
				break;
			}
		}
	}
	if (data)
		XFree (data);
	return found;
}

static void
wait_until_managed (Display *display, Window window)
{
	gint64 end = g_get_monotonic_time () + WAIT_MICROSECONDS;

	while (!client_list_contains (display, window)) {
		g_assert_cmpint (g_get_monotonic_time (), <, end);
		g_usleep (10000);
	}
}

static void
send_client_message (Display *display, Window window, Atom message_type,
                     long d0, long d1, long d2, long d3, long d4)
{
	XEvent ev;

	memset (&ev, 0, sizeof (ev));
	ev.xclient.type = ClientMessage;
	ev.xclient.window = window;
	ev.xclient.message_type = message_type;
	ev.xclient.format = 32;
	ev.xclient.data.l[0] = d0;
	ev.xclient.data.l[1] = d1;
	ev.xclient.data.l[2] = d2;
	ev.xclient.data.l[3] = d3;
	ev.xclient.data.l[4] = d4;

	XSendEvent (display, DefaultRootWindow (display), False,
	            SubstructureRedirectMask | SubstructureNotifyMask, &ev);
	XSync (display, False);
}

static void
test_fixed_size_window_fullscreen (void)
{
	Wm wm;
	Window window;
	XSizeHints *hints;
	Atom state_atom, fs_atom;
	int screen_w, screen_h;

	wm_start (&wm);
	screen_w = DisplayWidth (wm.display, DefaultScreen (wm.display));
	screen_h = DisplayHeight (wm.display, DefaultScreen (wm.display));

	window = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                              40, 40, 320, 240, 0, 0, 0);
	hints = XAllocSizeHints ();
	hints->flags = PMinSize | PMaxSize;
	hints->min_width = 320;
	hints->min_height = 240;
	hints->max_width = 320;
	hints->max_height = 240;
	XSetWMNormalHints (wm.display, window, hints);
	XFree (hints);

	XMapWindow (wm.display, window);
	XSync (wm.display, False);
	wait_until_framed (wm.display, window);

	state_atom = XInternAtom (wm.display, "_NET_WM_STATE", False);
	fs_atom = XInternAtom (wm.display, "_NET_WM_STATE_FULLSCREEN", False);
	send_client_message (wm.display, window, state_atom, 1 /* _NET_WM_STATE_ADD */,
	                     (long) fs_atom, 0, 1, 0);

	wait_for_atom_in_prop (wm.display, window, state_atom, fs_atom, TRUE);
	wait_for_window_geometry (wm.display, window, 0, 0, screen_w, screen_h);

	g_free (wm_stop (&wm));
}

static void
test_fullscreen_window_still_allows_fullscreen (void)
{
	Wm wm;
	Window window;
	Atom actions, resize, fullscreen;

	wm_start (&wm);
	actions = XInternAtom (wm.display, "_NET_WM_ALLOWED_ACTIONS", False);
	resize = XInternAtom (wm.display, "_NET_WM_ACTION_RESIZE", False);
	fullscreen = XInternAtom (wm.display, "_NET_WM_ACTION_FULLSCREEN", False);

	window = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, window);
	wait_for_atom_in_prop (wm.display, window, actions, resize, TRUE);
	g_assert_true (window_has_atom_in_prop (wm.display, window, actions, fullscreen));

	send_client_message (wm.display, window, XInternAtom (wm.display, "_NET_WM_STATE", False), 1 /* _NET_WM_STATE_ADD */,
	                     (long) XInternAtom (wm.display, "_NET_WM_STATE_FULLSCREEN", False), 0, 1, 0);

	/* A fullscreen window can't be resized, so this shows that Metacity updated the actions. */
	wait_for_atom_in_prop (wm.display, window, actions, resize, FALSE);
	g_assert_true (window_has_atom_in_prop (wm.display, window, actions, fullscreen));

	g_free (wm_stop (&wm));
}

static void
test_borderless_fullscreen_ignores_panel_strut (void)
{
	Wm wm;
	Window panel, probe, game;
	Atom type_atom, dock_atom, strut_partial_atom, motif_atom;
	unsigned long strut[12] = { 0 };
	unsigned long motif_hints[5] = { 2 /* MWM_HINTS_DECORATIONS */, 0, 0, 0, 0 };
	int screen_w, screen_h;
	int px = 0, py = 0, pw = 0, ph = 0;

	wm_start (&wm);
	screen_w = DisplayWidth (wm.display, DefaultScreen (wm.display));
	screen_h = DisplayHeight (wm.display, DefaultScreen (wm.display));

	type_atom = XInternAtom (wm.display, "_NET_WM_WINDOW_TYPE", False);
	dock_atom = XInternAtom (wm.display, "_NET_WM_WINDOW_TYPE_DOCK", False);
	strut_partial_atom = XInternAtom (wm.display, "_NET_WM_STRUT_PARTIAL", False);
	motif_atom = XInternAtom (wm.display, "_MOTIF_WM_HINTS", False);

	panel = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                             0, 0, (unsigned int) screen_w, 24, 0, 0, 0);
	XChangeProperty (wm.display, panel, type_atom, XA_ATOM, 32, PropModeReplace,
	                 (unsigned char *) &dock_atom, 1);
	strut[2] = 24; /* top */
	strut[8] = 0;  /* top_start_x */
	strut[9] = (unsigned long) (screen_w - 1); /* top_end_x */
	XChangeProperty (wm.display, panel, strut_partial_atom, XA_CARDINAL, 32, PropModeReplace,
	                 (unsigned char *) strut, 12);
	XMapWindow (wm.display, panel);
	XSync (wm.display, False);
	wait_until_managed (wm.display, panel);

	/* Confirm the panel strut actually pushes down normal windows. */
	probe = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, probe);
	g_assert_true (get_window_root_geometry (wm.display, probe, &px, &py, &pw, &ph));
	g_assert_cmpint (py, >=, 24);

	/* Map an undecorated full-monitor window without _NET_WM_STATE_FULLSCREEN. */
	game = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                            0, 0, (unsigned int) screen_w, (unsigned int) screen_h, 0, 0, 0);
	XChangeProperty (wm.display, game, motif_atom, motif_atom, 32, PropModeReplace,
	                 (unsigned char *) motif_hints, 5);
	XMapWindow (wm.display, game);
	XSync (wm.display, False);
	wait_until_managed (wm.display, game);

	/* Must stay at (0, 0) instead of getting pushed below the 24px top panel. */
	wait_for_window_geometry (wm.display, game, 0, 0, screen_w, screen_h);

	g_free (wm_stop (&wm));
}

static void
test_fullscreen_monitors_multihead (void)
{
	Wm wm;
	char **envp;
	Window window;
	Atom supported_atom, fs_monitors_atom, state_atom, fs_atom;
	Atom type;
	int format;
	unsigned long n_items, bytes_after;
	unsigned char *data = NULL;
	int screen_w, screen_h;
	gint64 end;

	envp = g_get_environ ();
	envp = g_environ_setenv (envp, "METACITY_DEBUG_XINERAMA", "1", TRUE);
	wm_start_env (&wm, envp);
	g_strfreev (envp);

	screen_w = DisplayWidth (wm.display, DefaultScreen (wm.display));
	screen_h = DisplayHeight (wm.display, DefaultScreen (wm.display));

	supported_atom = XInternAtom (wm.display, "_NET_SUPPORTED", False);
	fs_monitors_atom = XInternAtom (wm.display, "_NET_WM_FULLSCREEN_MONITORS", False);
	state_atom = XInternAtom (wm.display, "_NET_WM_STATE", False);
	fs_atom = XInternAtom (wm.display, "_NET_WM_STATE_FULLSCREEN", False);

	g_assert_true (window_has_atom_in_prop (wm.display, DefaultRootWindow (wm.display),
	                                        supported_atom, fs_monitors_atom));

	/* Put the pointer on monitor 0 so the window opens on monitor 0. */
	XWarpPointer (wm.display, None, DefaultRootWindow (wm.display), 0, 0, 0, 0, 10, 10);
	XSync (wm.display, False);

	window = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                              10, 10, 200, 150, 0, 0, 0);
	XMapWindow (wm.display, window);
	XSync (wm.display, False);
	wait_until_framed (wm.display, window);

	/* Fullscreen on monitor 0 first (left half of screen under METACITY_DEBUG_XINERAMA). */
	send_client_message (wm.display, window, state_atom, 1, (long) fs_atom, 0, 1, 0);
	wait_for_window_geometry (wm.display, window, 0, 0, screen_w / 2, screen_h);

	/* Span across both monitors 0 and 1 via _NET_WM_FULLSCREEN_MONITORS. */
	send_client_message (wm.display, window, fs_monitors_atom, 0, 0, 0, 1, 1);
	wait_for_window_geometry (wm.display, window, 0, 0, screen_w, screen_h);

	/* Property should be stored on the client window. */
	end = g_get_monotonic_time () + WAIT_MICROSECONDS;
	while (g_get_monotonic_time () < end) {
		if (XGetWindowProperty (wm.display, window, fs_monitors_atom, 0, 4, False, XA_CARDINAL,
		                        &type, &format, &n_items, &bytes_after, &data) == Success &&
		    type == XA_CARDINAL && format == 32 && n_items == 4 && data != NULL) {
			unsigned long *vals = (unsigned long *) data;
			g_assert_cmpuint (vals[0], ==, 0);
			g_assert_cmpuint (vals[1], ==, 0);
			g_assert_cmpuint (vals[2], ==, 0);
			g_assert_cmpuint (vals[3], ==, 1);
			XFree (data);
			data = NULL;
			break;
		}
		if (data) {
			XFree (data);
			data = NULL;
		}
		g_usleep (10000);
	}

	/* Invalid indices clear _NET_WM_FULLSCREEN_MONITORS and return to single monitor. */
	send_client_message (wm.display, window, fs_monitors_atom, -1, -1, -1, -1, 1);
	wait_for_window_geometry (wm.display, window, 0, 0, screen_w / 2, screen_h);

	g_free (wm_stop (&wm));
}

static void
test_fullscreen_focus_with_stale_timestamp (void)
{
	Wm wm;
	Window launcher, normal_stale, fs_stale, fs_optout;
	Atom user_time_atom, state_atom, fs_atom, active_atom, attention_atom;
	unsigned long ts;
	gint64 end;

	wm_start (&wm);

	user_time_atom = XInternAtom (wm.display, "_NET_WM_USER_TIME", False);
	state_atom = XInternAtom (wm.display, "_NET_WM_STATE", False);
	fs_atom = XInternAtom (wm.display, "_NET_WM_STATE_FULLSCREEN", False);
	active_atom = XInternAtom (wm.display, "_NET_ACTIVE_WINDOW", False);
	attention_atom = XInternAtom (wm.display, "_NET_WM_STATE_DEMANDS_ATTENTION", False);

	/* Map launcher window and record recent user interaction timestamp. */
	launcher = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, launcher);
	wait_for_active_window (wm.display, launcher);

	ts = 50000;
	XChangeProperty (wm.display, launcher, user_time_atom, XA_CARDINAL, 32, PropModeReplace,
	                 (unsigned char *) &ts, 1);
	XSync (wm.display, False);

	/* Map a normal window with a stale timestamp: focus-stealing prevention keeps focus on launcher. */
	normal_stale = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                                    30, 30, 200, 150, 0, 0, 0);
	ts = 10000;
	XChangeProperty (wm.display, normal_stale, user_time_atom, XA_CARDINAL, 32, PropModeReplace,
	                 (unsigned char *) &ts, 1);
	XMapWindow (wm.display, normal_stale);
	XSync (wm.display, False);
	wait_until_framed (wm.display, normal_stale);
	g_assert_true (get_active_window (wm.display) == launcher);

	/* Map a fullscreen game window with the same stale timestamp: it should receive focus. */
	fs_stale = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                                0, 0, 320, 240, 0, 0, 0);
	XChangeProperty (wm.display, fs_stale, state_atom, XA_ATOM, 32, PropModeReplace,
	                 (unsigned char *) &fs_atom, 1);
	ts = 10000;
	XChangeProperty (wm.display, fs_stale, user_time_atom, XA_CARDINAL, 32, PropModeReplace,
	                 (unsigned char *) &ts, 1);
	XMapWindow (wm.display, fs_stale);
	XSync (wm.display, False);
	wait_for_active_window (wm.display, fs_stale);

	/* Explicit _NET_WM_USER_TIME == 0 opt-out must still prevent focus even when fullscreen. */
	fs_optout = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                                 0, 0, 320, 240, 0, 0, 0);
	XChangeProperty (wm.display, fs_optout, state_atom, XA_ATOM, 32, PropModeReplace,
	                 (unsigned char *) &fs_atom, 1);
	ts = 0;
	XChangeProperty (wm.display, fs_optout, user_time_atom, XA_CARDINAL, 32, PropModeReplace,
	                 (unsigned char *) &ts, 1);
	XMapWindow (wm.display, fs_optout);
	XSync (wm.display, False);
	wait_until_managed (wm.display, fs_optout);
	g_assert_true (get_active_window (wm.display) == fs_stale);

	/* Reactivate launcher with a fresh timestamp (0 -> roundtrip) and advance last_user_time. */
	send_client_message (wm.display, launcher, active_atom, 2, 0, 0, 0, 0);
	wait_for_active_window (wm.display, launcher);

	/* Stale _NET_ACTIVE_WINDOW on normal window only sets DEMANDS_ATTENTION. */
	send_client_message (wm.display, normal_stale, active_atom, 1, 1, 0, 0, 0);
	end = g_get_monotonic_time () + WAIT_MICROSECONDS;
	while (!window_has_atom_in_prop (wm.display, normal_stale, state_atom, attention_atom)) {
		g_assert_cmpint (g_get_monotonic_time (), <, end);
		g_usleep (10000);
	}
	g_assert_true (get_active_window (wm.display) == launcher);

	/* Stale _NET_ACTIVE_WINDOW on fullscreen window activates it instead of burying it. */
	send_client_message (wm.display, fs_stale, active_atom, 1, 1, 0, 0, 0);
	wait_for_active_window (wm.display, fs_stale);

	g_free (wm_stop (&wm));
}

static void
test_internal_edge_strut_does_not_corrupt_adjacent_monitor (void)
{
	Wm wm;
	char **envp;
	Window panel, win0;
	Atom type_atom, dock_atom, strut_partial_atom, state_atom, max_h_atom, max_v_atom;
	unsigned long strut[12] = { 0 };
	int screen_w, screen_h, mon0_w;
	int x = 0, y = 0, w = 0, h = 0;

	envp = g_get_environ ();
	envp = g_environ_setenv (envp, "METACITY_DEBUG_XINERAMA", "1", TRUE);
	wm_start_env (&wm, envp);
	g_strfreev (envp);

	screen_w = DisplayWidth (wm.display, DefaultScreen (wm.display));
	screen_h = DisplayHeight (wm.display, DefaultScreen (wm.display));
	mon0_w = screen_w / 2;

	type_atom = XInternAtom (wm.display, "_NET_WM_WINDOW_TYPE", False);
	dock_atom = XInternAtom (wm.display, "_NET_WM_WINDOW_TYPE_DOCK", False);
	strut_partial_atom = XInternAtom (wm.display, "_NET_WM_STRUT_PARTIAL", False);
	state_atom = XInternAtom (wm.display, "_NET_WM_STATE", False);
	max_h_atom = XInternAtom (wm.display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
	max_v_atom = XInternAtom (wm.display, "_NET_WM_STATE_MAXIMIZED_VERT", False);

	/* Panel on the left edge of monitor 1 (internal seam): left = mon0_w + 32. */
	panel = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                             mon0_w, 0, 32, (unsigned int) screen_h, 0, 0, 0);
	XChangeProperty (wm.display, panel, type_atom, XA_ATOM, 32, PropModeReplace,
	                 (unsigned char *) &dock_atom, 1);
	strut[0] = (unsigned long) (mon0_w + 32); /* left */
	strut[4] = 0;
	strut[5] = (unsigned long) (screen_h - 1);
	XChangeProperty (wm.display, panel, strut_partial_atom, XA_CARDINAL, 32, PropModeReplace,
	                 (unsigned char *) strut, 12);
	XMapWindow (wm.display, panel);
	XSync (wm.display, False);
	wait_until_managed (wm.display, panel);

	/* Put pointer on monitor 0 so win0 is placed on monitor 0. */
	XWarpPointer (wm.display, None, DefaultRootWindow (wm.display), 0, 0, 0, 0, 10, 10);
	XSync (wm.display, False);

	/* Map and maximize a window on monitor 0: it must fill monitor 0, not shrink to 100px! */
	win0 = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                            10, 10, 200, 150, 0, 0, 0);
	XMapWindow (wm.display, win0);
	XSync (wm.display, False);
	wait_until_framed (wm.display, win0);

	send_client_message (wm.display, win0, state_atom, 1, (long) max_h_atom, (long) max_v_atom, 1, 0);

	{
		gint64 end = g_get_monotonic_time () + WAIT_MICROSECONDS;
		while (g_get_monotonic_time () < end) {
			if (get_window_root_geometry (wm.display, win0, &x, &y, &w, &h) &&
			    w > mon0_w - 64)
				break;
			g_usleep (10000);
		}
		g_assert_cmpint (w, >, mon0_w - 64);
	}

	g_free (wm_stop (&wm));
}

static void
test_initial_fullscreen_opens_on_pointer_monitor (void)
{
	Wm wm;
	char **envp;
	Window window;
	Atom state_atom, fs_atom;
	int screen_w, screen_h, mon0_w;

	envp = g_get_environ ();
	envp = g_environ_setenv (envp, "METACITY_DEBUG_XINERAMA", "1", TRUE);
	wm_start_env (&wm, envp);
	g_strfreev (envp);

	screen_w = DisplayWidth (wm.display, DefaultScreen (wm.display));
	screen_h = DisplayHeight (wm.display, DefaultScreen (wm.display));
	mon0_w = screen_w / 2;

	/* Place pointer on monitor 1 (right half). */
	XWarpPointer (wm.display, None, DefaultRootWindow (wm.display),
	              0, 0, 0, 0, mon0_w + 50, 50);
	XSync (wm.display, False);

	state_atom = XInternAtom (wm.display, "_NET_WM_STATE", False);
	fs_atom = XInternAtom (wm.display, "_NET_WM_STATE_FULLSCREEN", False);

	window = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                              0, 0, 320, 240, 0, 0, 0);
	XChangeProperty (wm.display, window, state_atom, XA_ATOM, 32, PropModeReplace,
	                 (unsigned char *) &fs_atom, 1);
	XMapWindow (wm.display, window);
	XSync (wm.display, False);

	wait_for_window_geometry (wm.display, window, mon0_w, 0, screen_w - mon0_w, screen_h);

	g_free (wm_stop (&wm));
}

static void
set_gconf_string (const char *key, const char *value)
{
	const char *argv[] = { g_getenv ("TEST_GCONFTOOL"), "--type", "string", "--set",
	                       key, value, NULL };
	gint status;

	g_assert_true (g_spawn_sync (NULL, (char **) argv, NULL, G_SPAWN_DEFAULT, NULL, NULL, NULL, NULL, &status, NULL));
	g_assert_true (g_spawn_check_wait_status (status, NULL));
}

static void
test_alt_tab_while_pointer_grabbed (void)
{
	Wm wm;
	Window other, game;
	Atom state_atom, fs_atom;
	KeyCode alt_kc, tab_kc;
	int status;

	set_gconf_string ("/apps/metacity/global_keybindings/switch_windows", "<Alt>Tab");
	wm_start (&wm);

	other = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, other);
	wait_for_active_window (wm.display, other);

	state_atom = XInternAtom (wm.display, "_NET_WM_STATE", False);
	fs_atom = XInternAtom (wm.display, "_NET_WM_STATE_FULLSCREEN", False);
	game = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                            0, 0, 320, 240, 0, 0, 0);
	XChangeProperty (wm.display, game, state_atom, XA_ATOM, 32, PropModeReplace,
	                 (unsigned char *) &fs_atom, 1);
	XMapWindow (wm.display, game);
	XSync (wm.display, False);
	wait_for_active_window (wm.display, game);

	/* Simulate a fullscreen game locking the mouse pointer via XGrabPointer. */
	status = XGrabPointer (wm.display, game, False,
	                       ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
	                       GrabModeAsync, GrabModeAsync, game, None, CurrentTime);
	g_assert_cmpint (status, ==, GrabSuccess);
	XSync (wm.display, False);

	alt_kc = XKeysymToKeycode (wm.display, XK_Alt_L);
	tab_kc = XKeysymToKeycode (wm.display, XK_Tab);
	g_assert_cmpuint (alt_kc, !=, 0);
	g_assert_cmpuint (tab_kc, !=, 0);

	XTestFakeKeyEvent (wm.display, alt_kc, True, CurrentTime);
	XTestFakeKeyEvent (wm.display, tab_kc, True, CurrentTime);
	XTestFakeKeyEvent (wm.display, tab_kc, False, CurrentTime);
	XSync (wm.display, False);
	g_usleep (100000);
	XTestFakeKeyEvent (wm.display, alt_kc, False, CurrentTime);
	XSync (wm.display, False);

	wait_for_active_window (wm.display, other);

	XUngrabPointer (wm.display, CurrentTime);
	XSync (wm.display, False);
	g_free (wm_stop (&wm));
}

static void
test_alt_tab_delivers_normal_focus_in (void)
{
	Wm wm;
	Window other, game;
	Atom state_atom, fs_atom;
	KeyCode alt_kc, tab_kc;
	gboolean got_normal_focus_in = FALSE;
	gint64 end;

	set_gconf_string ("/apps/metacity/global_keybindings/switch_windows", "<Alt>Tab");
	wm_start (&wm);

	other = map_window (wm.display, FALSE);
	wait_until_framed (wm.display, other);
	wait_for_active_window (wm.display, other);

	state_atom = XInternAtom (wm.display, "_NET_WM_STATE", False);
	fs_atom = XInternAtom (wm.display, "_NET_WM_STATE_FULLSCREEN", False);
	game = XCreateSimpleWindow (wm.display, DefaultRootWindow (wm.display),
	                            0, 0, 320, 240, 0, 0, 0);
	XChangeProperty (wm.display, game, state_atom, XA_ATOM, 32, PropModeReplace,
	                 (unsigned char *) &fs_atom, 1);
	XSelectInput (wm.display, game, FocusChangeMask);
	XMapWindow (wm.display, game);
	XSync (wm.display, False);
	wait_for_active_window (wm.display, game);

	/* Minimize game (as SDL2 does on focus loss) and activate other. */
	XIconifyWindow (wm.display, game, DefaultScreen (wm.display));
	XSync (wm.display, False);
	wait_for_active_window (wm.display, other);

	/* Drain any prior FocusIn/FocusOut events. */
	XSync (wm.display, False);
	while (XPending (wm.display)) {
		XEvent ev;
		XNextEvent (wm.display, &ev);
	}

	/* Alt+Tab back to game and verify it receives FocusIn with NotifyNormal
	 * (not only NotifyWhileGrabbed/NotifyUngrab, which SDL2 ignores). */
	alt_kc = XKeysymToKeycode (wm.display, XK_Alt_L);
	tab_kc = XKeysymToKeycode (wm.display, XK_Tab);
	XTestFakeKeyEvent (wm.display, alt_kc, True, CurrentTime);
	XTestFakeKeyEvent (wm.display, tab_kc, True, CurrentTime);
	XTestFakeKeyEvent (wm.display, tab_kc, False, CurrentTime);
	XSync (wm.display, False);
	g_usleep (100000);
	XTestFakeKeyEvent (wm.display, alt_kc, False, CurrentTime);
	XSync (wm.display, False);

	wait_for_active_window (wm.display, game);

	end = g_get_monotonic_time () + 2 * G_USEC_PER_SEC;
	while (g_get_monotonic_time () < end && !got_normal_focus_in) {
		while (XPending (wm.display)) {
			XEvent ev;
			XNextEvent (wm.display, &ev);
			if (ev.type == FocusIn &&
			    ev.xfocus.window == game &&
			    ev.xfocus.mode == NotifyNormal) {
				got_normal_focus_in = TRUE;
				break;
			}
		}
		if (!got_normal_focus_in)
			g_usleep (10000);
	}

	g_assert_true (got_normal_focus_in);
	g_free (wm_stop (&wm));
}

/* Metacity's default theme is Atlanta, which it finds in the home folder's themes. */
static void
install_theme (void)
{
	g_autofree char *folder = g_build_filename (g_get_home_dir (), ".themes", "Atlanta", NULL);
	g_autofree char *link = g_build_filename (folder, "metacity-1", NULL);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	g_assert_cmpint (symlink (SOURCE_DIR "/themes/Atlanta", link), ==, 0);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	/* The GConf runner gives the test a private, temporary home folder, which install_theme writes into. */
	if (!g_getenv ("GCONF_DEFAULT_SOURCE_PATH"))
		g_error ("Run this test with run-with-gconfd.");
	install_theme ();

	g_test_add_func ("/wm/frames-normal-window", test_frames_normal_window);
	g_test_add_func ("/wm/leaves-override-redirect-window-alone", test_leaves_override_redirect_window_alone);
	g_test_add_func ("/wm/close-and-reopen-window", test_close_and_reopen_window);
	g_test_add_func ("/wm/accessibility-modules-load-when-found", test_accessibility_modules_load_when_found);
	g_test_add_func ("/wm/fixed-size-window-fullscreen", test_fixed_size_window_fullscreen);
	g_test_add_func ("/wm/fullscreen-window-still-allows-fullscreen", test_fullscreen_window_still_allows_fullscreen);
	g_test_add_func ("/wm/borderless-fullscreen-ignores-panel-strut", test_borderless_fullscreen_ignores_panel_strut);
	g_test_add_func ("/wm/fullscreen-monitors-multihead", test_fullscreen_monitors_multihead);
	g_test_add_func ("/wm/fullscreen-focus-with-stale-timestamp", test_fullscreen_focus_with_stale_timestamp);
	g_test_add_func ("/wm/internal-edge-strut-does-not-corrupt-adjacent-monitor", test_internal_edge_strut_does_not_corrupt_adjacent_monitor);
	g_test_add_func ("/wm/initial-fullscreen-opens-on-pointer-monitor", test_initial_fullscreen_opens_on_pointer_monitor);
	g_test_add_func ("/wm/alt-tab-while-pointer-grabbed", test_alt_tab_while_pointer_grabbed);
	g_test_add_func ("/wm/alt-tab-delivers-normal-focus-in", test_alt_tab_delivers_normal_focus_in);

	return g_test_run ();
}
