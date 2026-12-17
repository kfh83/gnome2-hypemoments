/* Runs whole sessions with the test client on a private display. */
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include "fake-logind.h"

#define TIMEOUT (30 * G_TIME_SPAN_SECOND)

static Display *display;
static char *log_file;
static GSubprocess *session;

static char *
read_log (void)
{
	char *text = NULL;

	g_file_get_contents (log_file, &text, NULL, NULL);
	return text != NULL ? text : g_strdup ("");
}

static void
wait_for_log (const char *line)
{
	gint64 end = g_get_monotonic_time () + TIMEOUT;

	while (g_get_monotonic_time () < end) {
		g_autofree char *text = read_log ();

		if (strstr (text, line) != NULL)
			return;
		g_usleep (20000);
	}
	g_error ("\"%s\" is missing in the log:\n%s", line, read_log ());
}

/* The login manager's requests go into the same log, so their order shows. */
static void
note_request (const char *method)
{
	FILE *file = fopen (log_file, "a");

	fprintf (file, "logind %s\n", method);
	fclose (file);
}

static FakeLogind logind = { "yes", "yes", note_request };

static void
run (const char *program, ...)
{
	g_autoptr (GPtrArray) arguments = g_ptr_array_new ();
	g_autoptr (GError) error = NULL;
	const char *argument;
	va_list list;
	int status;

	g_ptr_array_add (arguments, (char *) program);
	va_start (list, program);
	do {
		argument = va_arg (list, const char *);
		g_ptr_array_add (arguments, (char *) argument);
	} while (argument != NULL);
	va_end (list);

	g_spawn_sync (NULL, (char **) arguments->pdata, NULL, G_SPAWN_STDOUT_TO_DEV_NULL, NULL, NULL, NULL, NULL, &status, &error);
	g_assert_no_error (error);
	g_assert_cmpint (status, ==, 0);
}

static void
set_option (const char *name, gboolean value)
{
	g_autofree char *key = g_strconcat ("/apps/gnome-session/options/", name, NULL);

	run (g_getenv ("TEST_GCONFTOOL"), "--type=bool", "--set", key, value ? "true" : "false", NULL);
}

/* Starts a session with two clients. The first one gets the arguments. */
static void
launch_session (const char *arguments)
{
	g_autofree char *path = g_build_filename (g_get_home_dir (), ".gnome2", "session", NULL);
	g_autofree char *folder = g_path_get_dirname (path);
	const char *client = g_getenv ("TEST_CLIENT");
	g_autofree char *clients = g_strdup_printf (
		"[Default]\nnum_clients=2\n"
		"0,id=id-late\n0,Priority=60\n0,RestartCommand=%s late --sm-client-id id-late\n"
		"1,id=id-early\n1,Priority=20\n1,RestartCommand=%s early %s --sm-client-id id-early\n",
		client, client, arguments);

	g_mkdir_with_parents (folder, 0700);
	g_assert_true (g_file_set_contents (path, clients, -1, NULL));
	g_unlink (log_file);
	session = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, NULL, g_getenv ("TEST_SESSION"), NULL);
	g_assert_nonnull (session);
}

static void
start_session (const char *arguments)
{
	launch_session (arguments);
	wait_for_log ("late start");
}

static void
end_session (void)
{
	g_autoptr (GError) error = NULL;

	g_subprocess_wait (session, NULL, &error);
	g_assert_no_error (error);
	g_assert_true (g_subprocess_get_if_exited (session));
	g_assert_cmpint (g_subprocess_get_exit_status (session), ==, 0);
	g_clear_object (&session);
}

/* The clients log the address of the session manager. */
static char *
session_address (void)
{
	gint64 end = g_get_monotonic_time () + TIMEOUT;

	while (g_get_monotonic_time () < end) {
		g_autofree char *text = read_log ();
		char *start = strstr (text, "late at ");

		if (start != NULL && strchr (start, '\n') != NULL)
			return g_strndup (start + 8, strchr (start, '\n') - start - 8);
		g_usleep (20000);
	}
	g_error ("The session has no address");
}

static void
save_command (const char *option)
{
	g_autofree char *address = session_address ();

	g_setenv ("SESSION_MANAGER", address, TRUE);
	run (g_getenv ("TEST_SAVE"), option, NULL);
	g_unsetenv ("SESSION_MANAGER");
}

/* The position of a line in the log */
static const char *
line (const char *text, const char *content)
{
	const char *found = strstr (text, content);

	if (found == NULL)
		g_error ("\"%s\" is missing in the log:\n%s", content, text);
	return found;
}

static void
test_start_and_end (void)
{
	g_autofree char *text = NULL;

	set_option ("logout_prompt", FALSE);
	start_session ("");
	save_command ("--kill");
	end_session ();

	text = read_log ();
	g_assert_true (line (text, "early start") < line (text, "late start"));
	line (text, "early die");
	line (text, "late die");
	g_assert_null (strstr (text, "logind"));
	/* what is installed beside the session manager */
	line (text, g_getenv ("TEST_CONFIG_DIR"));
	/* no connections from the network unless the user allows them */
	g_assert_nonnull (strstr (text, "at local/"));
	g_assert_null (strstr (text, "inet"));
}

static void
test_network (void)
{
	g_autofree char *address = NULL;

	set_option ("logout_prompt", FALSE);
	set_option ("allow_tcp_connections", TRUE);
	start_session ("");
	address = session_address ();
	g_assert_nonnull (strstr (address, "inet"));
	save_command ("--kill");
	end_session ();
	set_option ("allow_tcp_connections", FALSE);
}

static void
test_save (void)
{
	g_autofree char *path = g_build_filename (g_get_home_dir (), ".gnome2", "session", NULL);
	g_autofree char *text = NULL;

	set_option ("logout_prompt", FALSE);
	set_option ("auto_save_session", TRUE);
	start_session ("");
	save_command ("--kill");
	end_session ();
	set_option ("auto_save_session", FALSE);

	g_assert_true (g_file_get_contents (path, &text, NULL, NULL));
	line (text, "id=id-early");
	line (text, "id=id-late");
	line (text, "num_clients=2");
}

/* The client refuses the first logout, and the session goes on. */
static void
test_cancel (void)
{
	g_autofree char *text = NULL;

	set_option ("logout_prompt", FALSE);
	start_session ("--cancel");
	save_command ("--kill");
	wait_for_log ("early cancelled");
	text = read_log ();
	g_assert_null (strstr (text, "die"));
	save_command ("--kill");
	end_session ();
}

/* Starts a program that takes part in the session. A critical message ends it. */
static GSubprocess *
start_in_session (const char *program)
{
	g_autoptr (GSubprocessLauncher) launcher = g_subprocess_launcher_new (G_SUBPROCESS_FLAGS_STDOUT_PIPE);
	g_autofree char *address = session_address ();
	GSubprocess *process;

	g_subprocess_launcher_setenv (launcher, "SESSION_MANAGER", address, TRUE);
	g_subprocess_launcher_setenv (launcher, "G_DEBUG", "fatal-criticals", TRUE);
	process = g_subprocess_launcher_spawn (launcher, NULL, program, NULL);
	g_assert_nonnull (process);
	return process;
}

/* The session manager ends the program too. */
static void
expect_success (GSubprocess *process)
{
	g_assert_true (g_subprocess_wait (process, NULL, NULL));
	g_assert_true (g_subprocess_get_if_exited (process));
	g_assert_cmpint (g_subprocess_get_exit_status (process), ==, 0);
}

static void
test_proxy (void)
{
	g_autoptr (GSubprocess) proxy = NULL, window = NULL;

	set_option ("logout_prompt", FALSE);
	start_session ("");
	proxy = start_in_session (g_getenv ("TEST_PROXY"));
	window = start_in_session (g_getenv ("TEST_WINDOW"));
	wait_for_log ("window in the session");
	save_command ("--kill");
	end_session ();
	wait_for_log ("window closed");
	expect_success (proxy);
}

/* Only one proxy runs on a display, also when one that crashed has left its entry in front of the running one. */
static void
test_second_proxy (void)
{
	g_autoptr (GSubprocess) proxy = NULL, window = NULL, second = NULL;
	Atom lock = XInternAtom (display, "GNOME_SM_PROXY", False);
	Window crashed = XCreateSimpleWindow (display, DefaultRootWindow (display), 0, 0, 1, 1, 0, 0, 0);

	set_option ("logout_prompt", FALSE);
	start_session ("");
	proxy = start_in_session (g_getenv ("TEST_PROXY"));
	window = start_in_session (g_getenv ("TEST_WINDOW"));
	wait_for_log ("window in the session");

	XDestroyWindow (display, crashed);
	XChangeProperty (display, DefaultRootWindow (display), lock, XA_CARDINAL, 32, PropModePrepend,
	                 (unsigned char *) &crashed, 1);
	XSync (display, False);
	second = start_in_session (g_getenv ("TEST_PROXY"));
	g_assert_true (g_subprocess_wait (second, NULL, NULL));
	g_assert_cmpint (g_subprocess_get_exit_status (second), ==, 1);

	save_command ("--kill");
	end_session ();
	expect_success (proxy);
}

/* Whether a window with this title is open anywhere below the parent */
static gboolean
has_window (Window parent, const char *title)
{
	Window root, above, *children;
	unsigned int count, i;
	char *name = NULL;
	gboolean found;

	found = XFetchName (display, parent, &name) && g_strcmp0 (name, title) == 0;
	XFree (name);
	if (found || !XQueryTree (display, parent, &root, &above, &children, &count))
		return found;
	for (i = 0; i < count && !found; i++)
		found = has_window (children[i], title);
	XFree (children);
	return found;
}

static int
ignore_error (Display *from, XErrorEvent *event)
{
	return 0;
}

static void
test_preferences (void)
{
	g_autoptr (GSubprocess) preferences = NULL;
	gint64 end = g_get_monotonic_time () + TIMEOUT;
	XErrorHandler handler;

	set_option ("logout_prompt", FALSE);
	start_session ("");
	preferences = start_in_session (g_getenv ("TEST_PREFERENCES"));
	/* Windows can close during the search. */
	handler = XSetErrorHandler (ignore_error);
	while (!has_window (DefaultRootWindow (display), "Sessions")) {
		g_assert_cmpint (g_get_monotonic_time (), <, end);
		g_usleep (50000);
	}
	XSetErrorHandler (handler);
	/* time to fill the list of programs */
	g_usleep (500000);
	save_command ("--kill");
	end_session ();
	expect_success (preferences);
}

static gboolean
has_window_of_size (int width, int height)
{
	Window root, parent, *children;
	unsigned int count, i;
	gboolean found = FALSE;

	XQueryTree (display, DefaultRootWindow (display), &root, &parent, &children, &count);
	for (i = 0; i < count; i++) {
		XWindowAttributes window;

		if (XGetWindowAttributes (display, children[i], &window) && window.map_state == IsViewable &&
		    window.width == width && window.height >= height)
			found = TRUE;
	}
	XFree (children);
	return found;
}

static void
test_splash_screen (void)
{
	const char *image = g_getenv ("TEST_SPLASH");
	XErrorHandler handler = XSetErrorHandler (ignore_error);
	gint64 end = g_get_monotonic_time () + TIMEOUT;
	int width, height;

	g_assert_nonnull (gdk_pixbuf_get_file_info (image, &width, &height));
	set_option ("logout_prompt", FALSE);
	set_option ("show_splash_screen", TRUE);
	run (g_getenv ("TEST_GCONFTOOL"), "--type=string", "--set", "/apps/gnome-session/options/splash_image", image, NULL);
	launch_session ("--slow");
	while (!has_window_of_size (width, height)) {
		g_assert_cmpint (g_get_monotonic_time (), <, end);
		g_usleep (20000);
	}
	wait_for_log ("late start");
	save_command ("--kill");
	end_session ();
	set_option ("show_splash_screen", FALSE);
	XSetErrorHandler (handler);
}

static void
press (KeySym key, gboolean down)
{
	XTestFakeKeyEvent (display, XKeysymToKeycode (display, key), down, 0);
	XSync (display, False);
}

static void
press_with_alt (KeySym key)
{
	press (XK_Alt_L, TRUE);
	press (key, TRUE);
	press (key, FALSE);
	press (XK_Alt_L, FALSE);
	g_usleep (300000);
}

/* The dialog has the keyboard while it is open. */
static void
wait_for_dialog (void)
{
	gint64 end = g_get_monotonic_time () + TIMEOUT;

	for (; g_get_monotonic_time () < end; g_usleep (50000)) {
		Window root, parent, *children;
		unsigned int count, i, found = 0;

		XQueryTree (display, DefaultRootWindow (display), &root, &parent, &children, &count);
		for (i = 0; i < count; i++) {
			XWindowAttributes window;

			XGetWindowAttributes (display, children[i], &window);
			/* the darkened screen and the dialog on it */
			if (window.map_state == IsViewable && window.override_redirect && window.width > 100 && window.height > 100)
				found++;
		}
		XFree (children);
		if (found >= 2) {
			g_usleep (300000);
			return;
		}
	}
	g_error ("The logout dialog didn't open");
}

/* The logout dialog holds up the program that asks for the logout. */
static void
save_command_without_waiting (void)
{
	g_autofree char *address = session_address ();
	g_autoptr (GSubprocess) save = NULL;

	g_setenv ("SESSION_MANAGER", address, TRUE);
	save = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, NULL, g_getenv ("TEST_SAVE"), "--kill", NULL);
	g_unsetenv ("SESSION_MANAGER");
	g_assert_nonnull (save);
}

static void
log_out_with_dialog (KeySym choice, const char *request)
{
	g_autofree char *text = NULL;

	set_option ("logout_prompt", TRUE);
	start_session ("");
	save_command_without_waiting ();
	wait_for_dialog ();
	if (choice != NoSymbol)
		press_with_alt (choice);
	press_with_alt (XK_o);
	end_session ();

	text = read_log ();
	if (request != NULL)
		/* The request comes when the session has ended. */
		g_assert_true (line (text, request) > line (text, "late die") && line (text, request) > line (text, "early die"));
	else
		g_assert_null (strstr (text, "logind"));
}

/* The dialog closes while the screen is still getting darker, and the session goes on. */
static void
test_dialog_cancel (void)
{
	g_autofree char *text = NULL;

	set_option ("logout_prompt", TRUE);
	start_session ("");
	save_command_without_waiting ();
	wait_for_dialog ();
	press (XK_Escape, TRUE);
	press (XK_Escape, FALSE);
	g_usleep (2 * G_USEC_PER_SEC);
	text = read_log ();
	g_assert_null (strstr (text, "die"));

	set_option ("logout_prompt", FALSE);
	save_command ("--kill");
	end_session ();
}

static void
test_dialog_log_out (void)
{
	log_out_with_dialog (NoSymbol, NULL);
}

static void
test_dialog_shut_down (void)
{
	log_out_with_dialog (XK_u, "logind PowerOff");
}

static void
test_dialog_restart (void)
{
	log_out_with_dialog (XK_r, "logind Reboot");
}

/* The logout dialog that a window manager handles, or None */
static Window
managed_dialog (void)
{
	Window root, parent, *children, dialog = None;
	unsigned int count, i;

	XQueryTree (display, DefaultRootWindow (display), &root, &parent, &children, &count);
	for (i = 0; i < count; i++) {
		XWindowAttributes window;
		char *name = NULL;

		/* The settings daemon can have messages open as well. */
		if (XGetWindowAttributes (display, children[i], &window) && window.map_state == IsViewable &&
		    !window.override_redirect && window.width > 100 && window.height > 100 &&
		    XFetchName (display, children[i], &name) && g_str_equal (name, "gnome-session"))
			dialog = children[i];
		XFree (name);
	}
	XFree (children);
	return dialog;
}

static Window
wait_for_managed_dialog (gboolean open)
{
	gint64 end = g_get_monotonic_time () + TIMEOUT;

	for (; g_get_monotonic_time () < end; g_usleep (50000)) {
		Window dialog = managed_dialog ();

		if ((dialog != None) == open) {
			g_usleep (300000);
			return dialog;
		}
	}
	g_error ("The logout dialog didn't %s", open ? "open" : "close");
}

/* Returns the values of a property with 32-bit items. Free them with XFree. */
static unsigned long *
get_property (Window window, const char *name, unsigned long *count)
{
	unsigned char *data = NULL;
	unsigned long left;
	Atom type;
	int format;

	XGetWindowProperty (display, window, XInternAtom (display, name, False), 0, 64, False, AnyPropertyType,
	                    &type, &format, count, &left, &data);
	return (unsigned long *) data;
}

static gboolean
has_state (Window window, const char *name)
{
	Atom state = XInternAtom (display, name, False);
	unsigned long count, i, *states = get_property (window, "_NET_WM_STATE", &count);
	gboolean found = FALSE;

	for (i = 0; i < count; i++)
		found |= states[i] == state;
	XFree (states);
	return found;
}

static Time
server_time (void)
{
	Window window = XCreateSimpleWindow (display, DefaultRootWindow (display), 0, 0, 1, 1, 0, 0, 0);
	XEvent event;

	XSelectInput (display, window, PropertyChangeMask);
	XChangeProperty (display, window, XA_WM_NAME, XA_STRING, 8, PropModeReplace, NULL, 0);
	XWindowEvent (display, window, PropertyChangeMask, &event);
	XDestroyWindow (display, window);
	return event.xproperty.time;
}

/* With accessibility the window manager places the dialog. It must not end up behind a window that was used later
 * than the last dialog, because the session waits for the answer. */
static void
test_dialog_accessible (void)
{
	XErrorHandler handler = XSetErrorHandler (ignore_error);
	unsigned long count, *user_time;
	Window dialog;
	Time asked;

	set_option ("logout_prompt", TRUE);
	g_setenv ("GTK_MODULES", "gail", TRUE);
	start_session ("");
	g_unsetenv ("GTK_MODULES");
	save_command_without_waiting ();
	dialog = wait_for_managed_dialog (TRUE);
	XSetInputFocus (display, dialog, RevertToPointerRoot, CurrentTime);
	press (XK_Escape, TRUE);
	press (XK_Escape, FALSE);
	wait_for_managed_dialog (FALSE);

	asked = server_time ();
	save_command_without_waiting ();
	dialog = wait_for_managed_dialog (TRUE);
	user_time = get_property (dialog, "_NET_WM_USER_TIME", &count);
	g_assert_cmpuint (count, ==, 1);
	g_assert_cmpuint (user_time[0], >=, asked);
	XFree (user_time);
	g_assert_true (has_state (dialog, "_NET_WM_STATE_ABOVE"));
	g_assert_true (has_state (dialog, "_NET_WM_STATE_STICKY"));

	XSetInputFocus (display, dialog, RevertToPointerRoot, CurrentTime);
	press_with_alt (XK_o);
	end_session ();
	XSetErrorHandler (handler);
}

int
main (int argc, char **argv)
{
	int result, event, error, major, minor;
	g_autofree char *schemas = g_strconcat ("--install-schema-file=", g_getenv ("TEST_SCHEMAS"), NULL);

	g_test_init (&argc, &argv, NULL);
	log_file = g_build_filename (g_get_home_dir (), "log", NULL);
	g_setenv ("TEST_LOG", log_file, TRUE);
	run (g_getenv ("TEST_GCONFTOOL"), schemas, NULL);
	set_option ("show_splash_screen", FALSE);

	display = XOpenDisplay (NULL);
	g_assert_nonnull (display);
	g_assert_true (XTestQueryExtension (display, &event, &error, &major, &minor));
	/* The dialog locks other programs out of the display. */
	XTestGrabControl (display, True);
	fake_logind_start (&logind);

	g_test_add_func ("/session/start-and-end", test_start_and_end);
	g_test_add_func ("/session/network", test_network);
	g_test_add_func ("/session/save", test_save);
	g_test_add_func ("/session/cancel", test_cancel);
	g_test_add_func ("/session/proxy", test_proxy);
	g_test_add_func ("/session/second-proxy", test_second_proxy);
	g_test_add_func ("/session/preferences", test_preferences);
	g_test_add_func ("/session/splash-screen", test_splash_screen);
	g_test_add_func ("/session/dialog/cancel", test_dialog_cancel);
	g_test_add_func ("/session/dialog/log-out", test_dialog_log_out);
	g_test_add_func ("/session/dialog/shut-down", test_dialog_shut_down);
	g_test_add_func ("/session/dialog/restart", test_dialog_restart);
	g_test_add_func ("/session/dialog/accessible", test_dialog_accessible);
	result = g_test_run ();

	fake_logind_leave ();
	fake_logind_stop ();
	XCloseDisplay (display);
	return result;
}
