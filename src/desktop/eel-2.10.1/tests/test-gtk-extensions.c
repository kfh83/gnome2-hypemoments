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

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/gtk-extensions/destroy-children", test_destroy_children);
	g_test_add_func ("/gtk-extensions/destroy-children-of-empty", test_destroy_children_of_empty);
	return g_test_run ();
}
