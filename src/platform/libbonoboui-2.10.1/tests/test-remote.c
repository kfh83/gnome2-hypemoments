/* Components of the samples, each in a program of its own */
#include <string.h>
#include <libgnomecanvas/libgnomecanvas.h>
#include <libbonoboui.h>
#include <bonobo/bonobo-control-internal.h>

static gboolean
quit_cb (gpointer data)
{
	*(gboolean *) data = TRUE;
	return FALSE;
}

static void
run_for (guint milliseconds)
{
	gboolean done = FALSE;

	g_timeout_add (milliseconds, quit_cb, &done);
	while (!done)
		g_main_context_iteration (NULL, TRUE);
}

static void
test_control (void)
{
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *control = bonobo_widget_new_control ("OAFIID:Bonobo_Sample_Entry", CORBA_OBJECT_NIL);
	GtkRequisition size;
	char *text = NULL;

	g_assert_nonnull (control);
	gtk_container_add (GTK_CONTAINER (window), control);
	gtk_widget_show_all (window);
	run_for (300);

	g_assert_cmpuint (gtk_socket_get_id (GTK_SOCKET (bonobo_control_frame_get_socket (
		bonobo_widget_get_control_frame (BONOBO_WIDGET (control))))), !=, 0);
	gtk_widget_size_request (control, &size);
	/* Three text entries */
	g_assert_cmpint (size.height, >, 40);

	bonobo_widget_set_property (BONOBO_WIDGET (control), "text", TC_CORBA_string, "remote", NULL);
	bonobo_widget_get_property (BONOBO_WIDGET (control), "text", TC_CORBA_string, &text, NULL);
	g_assert_cmpstr (text, ==, "remote");
	g_free (text);

	gtk_widget_destroy (window);
	run_for (100);
}

/* The circle draws itself on the canvas of this program. */
static void
test_canvas_item (void)
{
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *canvas = gnome_canvas_new ();
	CORBA_Environment ev;
	Bonobo_Unknown factory;
	GdkPixbuf *pixbuf;
	const guchar *pixels;
	guint blue = 0;

	CORBA_exception_init (&ev);
	factory = bonobo_activation_activate_from_id ("OAFIID:CircleItem", 0, NULL, &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_true (factory != CORBA_OBJECT_NIL);

	gnome_canvas_set_scroll_region (GNOME_CANVAS (canvas), -100.0, -100.0, 100.0, 100.0);
	gtk_widget_set_size_request (canvas, 200, 200);
	gtk_container_add (GTK_CONTAINER (window), canvas);
	gnome_canvas_item_new (gnome_canvas_root (GNOME_CANVAS (canvas)), BONOBO_TYPE_CANVAS_ITEM,
			       "corba_factory", factory, NULL);
	bonobo_object_release_unref (factory, NULL);
	gtk_widget_show_all (window);
	run_for (500);

	pixbuf = gdk_pixbuf_get_from_drawable (NULL, GTK_LAYOUT (canvas)->bin_window, NULL, 0, 0, 0, 0, 200, 200);
	pixels = gdk_pixbuf_get_pixels (pixbuf);
	for (guint y = 0; y < 200; y++)
		for (guint x = 0; x < 200; x++) {
			const guchar *pixel = pixels + y * (guint) gdk_pixbuf_get_rowstride (pixbuf) + x * 3;

			blue += pixel[0] == 0 && pixel[1] == 0 && pixel[2] == 255;
		}
	/* A circle of 20 pixels covers about 314 of them. */
	g_assert_cmpuint (blue, >, 200);
	g_assert_cmpuint (blue, <, 400);

	g_object_unref (pixbuf);
	gtk_widget_destroy (window);
	run_for (100);
}

int
main (int argc, char **argv)
{
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_true (bonobo_ui_init ("test-remote", VERSION, &argc, argv));
	bonobo_activate ();

	g_test_add_func ("/remote/control", test_control);
	g_test_add_func ("/remote/canvas-item", test_canvas_item);
	status = g_test_run ();

	return bonobo_ui_debug_shutdown () ? 1 : status;
}
