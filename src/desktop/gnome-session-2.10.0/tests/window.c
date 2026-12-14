/* A program that knows nothing of session managers. It opens a window, and writes into the file TEST_LOG when
 * gnome-smproxy has made the window a part of the session and when it is told to close. */
#include <stdio.h>
#include <stdlib.h>
#include <glib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

static void
write_log (const char *event)
{
	FILE *file = fopen (g_getenv ("TEST_LOG"), "a");

	fprintf (file, "window %s\n", event);
	fclose (file);
}

static int
closed (Display *display)
{
	write_log ("closed");
	exit (0);
}

int
main (int argc, char **argv)
{
	Display *display = XOpenDisplay (NULL);
	XClassHint class = { (char *) "plain", (char *) "Plain" };
	XTextProperty name = { (unsigned char *) "plain window", XA_STRING, 8, 12 }, host = { (unsigned char *) "host", XA_STRING, 8, 4 };
	long state[] = { NormalState, None };
	Atom id, state_atom;
	Window window;

	XSetIOErrorHandler (closed);
	id = XInternAtom (display, "SM_CLIENT_ID", False);
	state_atom = XInternAtom (display, "WM_STATE", False);
	window = XCreateSimpleWindow (display, DefaultRootWindow (display), 0, 0, 50, 50, 0, 0, 0);
	XSelectInput (display, window, PropertyChangeMask);
	XSetWMProperties (display, window, &name, NULL, argv, argc, NULL, NULL, &class);
	XSetWMClientMachine (display, window, &host);
	XMapWindow (display, window);
	/* A window manager sets this. */
	XChangeProperty (display, window, state_atom, state_atom, 32, PropModeReplace, (unsigned char *) state, 2);

	for (;;) {
		XEvent event;

		XNextEvent (display, &event);
		if (event.type == PropertyNotify && event.xproperty.atom == id)
			write_log ("in the session");
	}
}
