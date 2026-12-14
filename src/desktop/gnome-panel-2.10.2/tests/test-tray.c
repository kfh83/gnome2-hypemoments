/* The notification area, with icons that the test draws on a connection of its own */
#include <gtk/gtk.h>
#include <string.h>
#include <X11/Xlib.h>
#include "eggtraymanager.h"

enum { REQUEST_DOCK, BEGIN_MESSAGE, CANCEL_MESSAGE };

static Display *client;
static EggTrayManager *manager;
static GtkWidget *box;
static char *message;

static Atom
atom (const char *name)
{
	return XInternAtom (client, name, False);
}

static void
settle (void)
{
	XSync (client, False);
	/* The second round handles what the first one caused. */
	for (int i = 0; i < 2; i++) {
		gdk_display_sync (gdk_display_get_default ());
		while (gtk_events_pending ())
			gtk_main_iteration ();
	}
}

static void
send_event (Window window, const char *type, int format, const void *data)
{
	Window tray = XGetSelectionOwner (client, atom ("_NET_SYSTEM_TRAY_S0"));
	XEvent event = { .xclient = { .type = ClientMessage, .window = window, .message_type = atom (type), .format = format } };

	g_assert_cmpuint (tray, !=, None);
	memcpy (&event.xclient.data, data, format == 8 ? 20 : sizeof event.xclient.data);
	XSendEvent (client, tray, False, NoEventMask, &event);
}

static void
send_request (Window window, long request, long first, long second, long third)
{
	send_event (window, "_NET_SYSTEM_TRAY_OPCODE", 32, (long[5]) { CurrentTime, request, first, second, third });
}

static Window
add_icon (void)
{
	Window window = XCreateSimpleWindow (client, DefaultRootWindow (client), 0, 0, 16, 16, 0, 0, 0);

	send_request (XGetSelectionOwner (client, atom ("_NET_SYSTEM_TRAY_S0")), REQUEST_DOCK, window, 0, 0);
	return window;
}

static guint
count_icons (void)
{
	GList *icons = gtk_container_get_children (GTK_CONTAINER (box));
	guint count = g_list_length (icons);

	g_list_free (icons);
	return count;
}

static void
icon_added (EggTrayManager *tray, GtkWidget *icon)
{
	gtk_box_pack_end (GTK_BOX (box), icon, FALSE, FALSE, 0);
	gtk_widget_show (icon);
}

static void
message_sent (EggTrayManager *tray, GtkWidget *icon, const char *text)
{
	g_free (message);
	message = g_strdup (text);
}

static void
test_icon (void)
{
	Window icon = add_icon ();

	settle ();
	g_assert_cmpuint (count_icons (), ==, 1);
	XDestroyWindow (client, icon);
	settle ();
	g_assert_cmpuint (count_icons (), ==, 0);
}

/* The icon's window is gone before the tray sees the request. */
static void
test_closed_icon (void)
{
	XDestroyWindow (client, add_icon ());
	settle ();
	g_assert_cmpuint (count_icons (), ==, 0);
}

static void
test_message (void)
{
	Window icon = add_icon ();

	settle ();
	send_request (icon, BEGIN_MESSAGE, 1000, 25, 7);
	send_event (icon, "_NET_SYSTEM_TRAY_MESSAGE_DATA", 8, "Tom & Jerry have new");
	send_event (icon, "_NET_SYSTEM_TRAY_MESSAGE_DATA", 8, " mail\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0");
	settle ();
	g_assert_cmpstr (message, ==, "Tom & Jerry have new mail");
	XDestroyWindow (client, icon);
	settle ();
}

/* A program can't make the tray allocate what it likes. */
static void
test_message_length (void)
{
	Window icon = add_icon ();
	long lengths[] = { -5, G_MAXLONG, 0 };

	settle ();
	g_clear_pointer (&message, g_free);
	for (gsize i = 0; i < G_N_ELEMENTS (lengths); i++) {
		send_request (icon, BEGIN_MESSAGE, 1000, lengths[i], i);
		send_event (icon, "_NET_SYSTEM_TRAY_MESSAGE_DATA", 8, "0123456789012345678");
		settle ();
		g_assert_null (message);
	}
	XDestroyWindow (client, icon);
	settle ();
}

static void
test_orientation (void)
{
	Window tray = XGetSelectionOwner (client, atom ("_NET_SYSTEM_TRAY_S0"));

	for (long expected = 0; expected < 2; expected++) {
		Atom type;
		int format;
		unsigned long count, rest;
		unsigned char *data = NULL;

		if (expected)
			egg_tray_manager_set_orientation (manager, GTK_ORIENTATION_VERTICAL);
		settle ();
		XGetWindowProperty (client, tray, atom ("_NET_SYSTEM_TRAY_ORIENTATION"), 0, 1, False, AnyPropertyType,
		                    &type, &format, &count, &rest, &data);
		g_assert_cmpuint (count, ==, 1);
		g_assert_cmpint (*(long *) data, ==, expected);
		XFree (data);
	}
}

int
main (int argc, char **argv)
{
	GtkWidget *window;
	int result;

	gtk_test_init (&argc, &argv, NULL);
	client = XOpenDisplay (NULL);
	g_assert_nonnull (client);
	window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	box = gtk_hbox_new (FALSE, 0);
	gtk_container_add (GTK_CONTAINER (window), box);
	gtk_widget_show_all (window);

	manager = egg_tray_manager_new ();
	g_assert_true (egg_tray_manager_manage_screen (manager, gdk_screen_get_default ()));
	g_signal_connect (manager, "tray_icon_added", G_CALLBACK (icon_added), NULL);
	g_signal_connect (manager, "message_sent", G_CALLBACK (message_sent), NULL);

	g_test_add_func ("/tray/icon", test_icon);
	g_test_add_func ("/tray/closed-icon", test_closed_icon);
	g_test_add_func ("/tray/message", test_message);
	g_test_add_func ("/tray/message-length", test_message_length);
	g_test_add_func ("/tray/orientation", test_orientation);
	result = g_test_run ();

	g_object_unref (manager);
	gtk_widget_destroy (window);
	XCloseDisplay (client);
	g_free (message);
	return result;
}
