#include <config.h>
#include <glib.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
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

/* Starts Metacity and waits until it manages the screen. */
static void
wm_start (Wm *wm)
{
	const char *argv[] = { METACITY_PATH, NULL };
	gint error_fd;
	gint64 end;

	g_assert_true (g_spawn_async_with_pipes (NULL, (char **) argv, NULL, G_SPAWN_DO_NOT_REAP_CHILD, NULL, NULL,
	                                         &wm->pid, NULL, NULL, &error_fd, NULL));
	wm->error_fd = error_fd;
	wm->display = XOpenDisplay (NULL);
	g_assert_nonnull (wm->display);

	end = g_get_monotonic_time () + WAIT_MICROSECONDS;
	while (!wm_check_is_set (wm->display)) {
		if (g_get_monotonic_time () >= end) {
			g_autofree char *errors = wm_stop (wm);
			g_error ("[!] Metacity didn't manage the screen. It wrote:\n%s", errors);
		}
		g_usleep (10000);
	}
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
		g_error ("[!] Run this test with run-with-gconfd.");
	install_theme ();

	g_test_add_func ("/wm/frames-normal-window", test_frames_normal_window);
	g_test_add_func ("/wm/leaves-override-redirect-window-alone", test_leaves_override_redirect_window_alone);
	g_test_add_func ("/wm/close-and-reopen-window", test_close_and_reopen_window);
	g_test_add_func ("/wm/accessibility-modules-load-when-found", test_accessibility_modules_load_when_found);

	return g_test_run ();
}
