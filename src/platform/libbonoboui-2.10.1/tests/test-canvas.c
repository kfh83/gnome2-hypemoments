#include <string.h>
#include <libgnomecanvas/libgnomecanvas.h>
#include <libgnomecanvas/gnome-canvas-clipgroup.h>
#include <libbonoboui.h>

static GnomeCanvasItem *shape;
static BonoboCanvasComponent *component;
static int focus_in = -1;

static gboolean
shape_event (GnomeCanvasItem *item, GdkEvent *event, gpointer data)
{
	if (event->type == GDK_FOCUS_CHANGE)
		focus_in = event->focus_change.in;
	return FALSE;
}

/* A red square from 10,10 to 50,50 */
static BonoboCanvasComponent *
create_component (GnomeCanvas *canvas, void *data)
{
	shape = gnome_canvas_item_new (gnome_canvas_root (canvas), GNOME_TYPE_CANVAS_RECT,
				       "x1", 10.0, "y1", 10.0, "x2", 50.0, "y2", 50.0,
				       "fill_color", "red", NULL);
	g_signal_connect (shape, "event", G_CALLBACK (shape_event), NULL);
	component = bonobo_canvas_component_new (shape);
	return component;
}

static void
run_events (void)
{
	for (guint i = 0; i < 20; i++) {
		while (g_main_context_iteration (NULL, FALSE))
			;
		g_usleep (2000);
	}
}

static gboolean
is_red (GtkWidget *canvas, int x, int y)
{
	GdkPixbuf *pixbuf = gdk_pixbuf_get_from_drawable (
		NULL, GTK_LAYOUT (canvas)->bin_window, NULL, x, y, 0, 0, 1, 1);
	const guchar *pixel = gdk_pixbuf_get_pixels (pixbuf);
	gboolean red = pixel[0] == 255 && pixel[1] == 0 && pixel[2] == 0;

	g_object_unref (pixbuf);
	return red;
}

static GtkWidget *
create_canvas (GtkWidget **window)
{
	GtkWidget *canvas = gnome_canvas_new ();

	*window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	gnome_canvas_set_scroll_region (GNOME_CANVAS (canvas), 0.0, 0.0, 200.0, 200.0);
	gtk_widget_set_size_request (canvas, 200, 200);
	gtk_container_add (GTK_CONTAINER (*window), canvas);
	return canvas;
}

static GnomeCanvasItem *
add_item (GnomeCanvasGroup *group)
{
	BonoboObject *factory = bonobo_canvas_component_factory_new (create_component, NULL);
	GnomeCanvasItem *item = gnome_canvas_item_new (group, BONOBO_TYPE_CANVAS_ITEM,
						       "corba_factory", BONOBO_OBJREF (factory), NULL);

	bonobo_object_unref (factory);
	return item;
}

static void
bounds_cb (BonoboCanvasComponent *object, const Bonobo_Canvas_DRect *box, CORBA_Environment *ev, Bonobo_Canvas_DRect *seen)
{
	g_assert_cmpint (ev->_major, ==, CORBA_NO_EXCEPTION);
	*seen = *box;
}

static void
test_item (void)
{
	GtkWidget *window, *canvas = create_canvas (&window);
	GnomeCanvasItem *item = add_item (gnome_canvas_root (GNOME_CANVAS (canvas)));
	Bonobo_Canvas_DRect box = {1, 2, 3, 4}, seen = {0, 0, 0, 0};
	GdkEvent *event;
	CORBA_Environment ev;

	gtk_widget_show_all (window);
	run_events ();
	g_assert_true (is_red (canvas, 30, 30));
	g_assert_false (is_red (canvas, 60, 60));

	for (gint in = 1; in >= 0; in--) {
		gboolean handled;

		event = gdk_event_new (GDK_FOCUS_CHANGE);
		event->focus_change.in = in;
		gnome_canvas_item_grab_focus (shape);
		focus_in = -1;
		g_signal_emit_by_name (item, "event", event, &handled);
		g_assert_cmpint (focus_in, ==, in);
		gdk_event_free (event);
	}

	CORBA_exception_init (&ev);
	g_signal_connect (component, "set_bounds", G_CALLBACK (bounds_cb), &seen);
	Bonobo_Canvas_Component_setBounds (BONOBO_OBJREF (component), &box, &ev);
	g_assert_false (BONOBO_EX (&ev));
	g_assert_cmpfloat (seen.y1, ==, box.y1);

	/* The component goes away with its item, and the canvas can change without them. */
	g_object_add_weak_pointer (G_OBJECT (component), (gpointer *) &component);
	gtk_object_destroy (GTK_OBJECT (item));
	g_assert_null (component);
	gtk_widget_set_size_request (canvas, 150, 150);
	run_events ();
	gtk_widget_destroy (window);
}

/* The clip path goes to the component with every update. */
static void
test_clip_path (void)
{
	GtkWidget *window, *canvas = create_canvas (&window);
	GnomeCanvasPathDef *path = gnome_canvas_path_def_new ();
	GnomeCanvasItem *group;

	gnome_canvas_path_def_moveto (path, 0, 0);
	gnome_canvas_path_def_lineto (path, 100, 0);
	gnome_canvas_path_def_lineto (path, 100, 100);
	gnome_canvas_path_def_lineto (path, 0, 100);
	gnome_canvas_path_def_closepath (path);
	group = gnome_canvas_item_new (gnome_canvas_root (GNOME_CANVAS (canvas)), GNOME_TYPE_CANVAS_CLIPGROUP,
				       "path", path, NULL);
	gnome_canvas_path_def_unref (path);
	add_item (GNOME_CANVAS_GROUP (group));

	gtk_widget_show_all (window);
	run_events ();
	g_assert_true (is_red (canvas, 30, 30));
	gtk_widget_destroy (window);
}

/* An object that can't create components leaves an empty item. */
static void
test_wrong_factory (void)
{
	GtkWidget *window, *canvas = create_canvas (&window);
	BonoboObject *other = BONOBO_OBJECT (bonobo_property_bag_new (NULL, NULL, NULL));

	g_test_expect_message ("Bonobo", G_LOG_LEVEL_WARNING, "*canvas component*");
	gnome_canvas_item_new (gnome_canvas_root (GNOME_CANVAS (canvas)), BONOBO_TYPE_CANVAS_ITEM,
			       "corba_factory", BONOBO_OBJREF (other), NULL);
	g_test_assert_expected_messages ();

	gtk_widget_show_all (window);
	run_events ();
	gtk_widget_destroy (window);
	bonobo_object_unref (other);
}

int
main (int argc, char **argv)
{
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_true (bonobo_ui_init ("test-canvas", VERSION, &argc, argv));
	bonobo_activate ();

	g_test_add_func ("/canvas/item", test_item);
	g_test_add_func ("/canvas/clip-path", test_clip_path);
	g_test_add_func ("/canvas/wrong-factory", test_wrong_factory);
	status = g_test_run ();

	return bonobo_ui_debug_shutdown () ? 1 : status;
}
