#include <string.h>
#include <gdk/gdkx.h>
#include <libbonoboui.h>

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

static guint all_dead;

static void
all_dead_cb (void)
{
	all_dead++;
}

/* A control that nobody embeds in time is counted as dead, and its timer has ended when it goes away. */
static void
test_purge (void)
{
	BonoboControl *control;

	bonobo_control_life_set_callback (all_dead_cb);
	bonobo_control_life_set_purge (20);
	control = bonobo_control_new (gtk_entry_new ());
	bonobo_control_life_set_purge (60000);
	bonobo_control_life_instrument (control);
	g_assert_cmpint (bonobo_control_life_get_count (), ==, 1);

	g_test_expect_message ("Bonobo", G_LOG_LEVEL_WARNING, "Never got frame*");
	run_for (200);
	g_test_assert_expected_messages ();
	g_assert_cmpint (bonobo_control_life_get_count (), ==, 0);
	g_assert_cmpuint (all_dead, ==, 1);

	bonobo_object_unref (BONOBO_OBJECT (control));
}

static Window
transient_for (GtkWidget *window)
{
	Window parent = None;

	XGetTransientForHint (GDK_WINDOW_XDISPLAY (window->window), GDK_WINDOW_XWINDOW (window->window), &parent);
	return parent;
}

/* Dialogs of a control belong to the window the control is in. */
static void
test_transient (void)
{
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	GtkWidget *dialog = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	BonoboControl *control = bonobo_control_new (gtk_entry_new ());
	GtkWidget *embedded = bonobo_widget_new_control_from_objref (BONOBO_OBJREF (control), CORBA_OBJECT_NIL);

	gtk_container_add (GTK_CONTAINER (window), embedded);
	gtk_widget_show_all (window);
	run_for (50);

	bonobo_control_set_transient_for (control, GTK_WINDOW (dialog), NULL);
	gtk_widget_show (dialog);
	g_assert_cmpuint (transient_for (dialog), ==, GDK_WINDOW_XWINDOW (window->window));

	bonobo_control_unset_transient_for (control, GTK_WINDOW (dialog), NULL);
	gdk_flush ();
	g_assert_cmpuint (transient_for (dialog), ==, None);

	bonobo_control_set_transient_for (control, GTK_WINDOW (dialog), NULL);
	gdk_flush ();
	g_assert_cmpuint (transient_for (dialog), ==, GDK_WINDOW_XWINDOW (window->window));

	gtk_widget_destroy (dialog);
	bonobo_object_unref (BONOBO_OBJECT (control));
	gtk_widget_destroy (window);
	run_for (50);
}

int
main (int argc, char **argv)
{
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_true (bonobo_ui_init ("test-control-life", VERSION, &argc, argv));
	bonobo_activate ();

	g_test_add_func ("/control-life/purge", test_purge);
	g_test_add_func ("/control-life/transient", test_transient);
	status = g_test_run ();

	return bonobo_ui_debug_shutdown () ? 1 : status;
}
