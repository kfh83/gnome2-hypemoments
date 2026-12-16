#include <eel/eel-gtk-extensions.h>
#include <gtk/gtk.h>

static void
test_destroy_children (void)
{
	GtkWidget *box = gtk_hbox_new (FALSE, 0);
	g_object_ref_sink (box);
	GtkWidget *child = gtk_label_new ("one");
	g_object_add_weak_pointer (G_OBJECT (child), (gpointer *) &child);
	gtk_container_add (GTK_CONTAINER (box), child);
	gtk_container_add (GTK_CONTAINER (box), gtk_label_new ("two"));

	eel_gtk_container_destroy_children (GTK_CONTAINER (box));

	g_assert_null (gtk_container_get_children (GTK_CONTAINER (box)));
	g_assert_null (child);
	g_object_unref (box);
}

static void
test_destroy_children_of_empty (void)
{
	GtkWidget *box = gtk_hbox_new (FALSE, 0);
	g_object_ref_sink (box);

	eel_gtk_container_destroy_children (GTK_CONTAINER (box));

	g_assert_null (gtk_container_get_children (GTK_CONTAINER (box)));
	g_object_unref (box);
}

static void
dummy_clicked (GtkButton *button, gpointer data)
{
}

static void
custom_destroy_cb (gpointer data)
{
	int *freed_count = data;
	(*freed_count)++;
}

static void
test_signal_connect_free_data (void)
{
	GtkWidget *button;
	int freed_count = 0;

	/* Test eel_gtk_signal_connect_free_data (frees heap string via g_free) */
	button = gtk_button_new ();
	g_object_ref_sink (button);
	eel_gtk_signal_connect_free_data (GTK_OBJECT (button),
					  "clicked",
					  G_CALLBACK (dummy_clicked),
					  g_strdup ("payload"));
	gtk_object_destroy (GTK_OBJECT (button));
	g_object_unref (button);

	/* Test eel_gtk_signal_connect_free_data_custom (invokes custom destroy with data) */
	button = gtk_button_new ();
	g_object_ref_sink (button);
	eel_gtk_signal_connect_free_data_custom (GTK_OBJECT (button),
						 "clicked",
						 G_CALLBACK (dummy_clicked),
						 &freed_count,
						 custom_destroy_cb);
	gtk_object_destroy (GTK_OBJECT (button));
	g_object_unref (button);
	g_assert_cmpint (freed_count, ==, 1);

	/* Test eel_gtk_signal_connect_full_while_alive with destroy_func */
	{
		GtkWidget *alive = gtk_label_new ("alive");
		g_object_ref_sink (alive);
		button = gtk_button_new ();
		g_object_ref_sink (button);
		eel_gtk_signal_connect_full_while_alive (GTK_OBJECT (button),
							 "clicked",
							 G_CALLBACK (dummy_clicked),
							 NULL,
							 &freed_count,
							 custom_destroy_cb,
							 FALSE,
							 FALSE,
							 GTK_OBJECT (alive));
		gtk_object_destroy (GTK_OBJECT (alive));
		g_object_unref (alive);
		gtk_object_destroy (GTK_OBJECT (button));
		g_object_unref (button);
		g_assert_cmpint (freed_count, ==, 2);
	}
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/gtk-extensions/destroy-children", test_destroy_children);
	g_test_add_func ("/gtk-extensions/destroy-children-of-empty", test_destroy_children_of_empty);
	g_test_add_func ("/gtk-extensions/signal-connect-free-data", test_signal_connect_free_data);
	return g_test_run ();
}
