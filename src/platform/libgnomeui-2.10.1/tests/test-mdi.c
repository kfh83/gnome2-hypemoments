#include "session.h"

static GtkWidget *marshalled_view, *marshalled_label;

static void
menus_marshal (GtkObject *object, gpointer data, guint n_args, GtkArg *args)
{
	g_assert_cmpuint (n_args, ==, 2);
	g_assert_true (GTK_VALUE_OBJECT (args[0]) == data);
	marshalled_view = GTK_WIDGET (GTK_VALUE_OBJECT (args[1]));
	*GTK_RETLOC_POINTER (args[2]) = NULL;
}

static void
label_marshal (GtkObject *object, gpointer data, guint n_args, GtkArg *args)
{
	g_assert_cmpuint (n_args, ==, 2);
	g_assert_true (GTK_VALUE_OBJECT (args[0]) == data);
	marshalled_label = (GtkWidget *) GTK_VALUE_OBJECT (args[1]);
	*GTK_RETLOC_OBJECT (args[2]) = GTK_OBJECT (marshalled_label ? marshalled_label : gtk_label_new ("label"));
}

static GtkWidget *
view_creator (GnomeMDIChild *child, gpointer data)
{
	return gtk_label_new (child->name);
}

static void
test_marshal (void)
{
	GnomeMDIGenericChild *child = g_object_ref_sink (gnome_mdi_generic_child_new ("child"));
	GnomeMDIChildClass *klass = GNOME_MDI_CHILD_GET_CLASS (child);
	GtkWidget *view = g_object_ref_sink (gtk_label_new ("view")), *label;

	gnome_mdi_generic_child_set_menu_creator_full (child, NULL, menus_marshal, child, NULL);
	gnome_mdi_generic_child_set_label_func_full (child, NULL, label_marshal, child, NULL);

	g_assert_null (klass->create_menus (GNOME_MDI_CHILD (child), view, NULL));
	g_assert_true (marshalled_view == view);
	label = g_object_ref_sink (klass->set_label (GNOME_MDI_CHILD (child), NULL, NULL));
	g_assert_null (marshalled_label);
	g_assert_true (klass->set_label (GNOME_MDI_CHILD (child), label, NULL) == label);

	g_object_unref (label);
	g_object_unref (view);
	gtk_object_destroy (GTK_OBJECT (child));
	g_object_unref (child);
}

/* Each child moves with its view when the windows change into pages and back. */
static gint
refuse_cb (GnomeMDI *mdi, GnomeMDIChild *child, gpointer data)
{
	return FALSE;
}

static gint
accept_cb (GnomeMDI *mdi, GnomeMDIChild *child, gpointer data)
{
	return TRUE;
}

/* One handler is enough to keep a child out. */
static void
test_refuse (void)
{
	GnomeMDI *mdi = GNOME_MDI (gnome_mdi_new ("test-mdi", "MDI"));
	GnomeMDIGenericChild *child = gnome_mdi_generic_child_new ("one");
	gulong refuse = g_signal_connect (mdi, "add_child", G_CALLBACK (refuse_cb), NULL);

	g_signal_connect (mdi, "add_child", G_CALLBACK (accept_cb), NULL);
	g_assert_false (gnome_mdi_add_child (mdi, GNOME_MDI_CHILD (child)));
	g_signal_handler_disconnect (mdi, refuse);
	g_assert_true (gnome_mdi_add_child (mdi, GNOME_MDI_CHILD (child)));
	gtk_object_destroy (GTK_OBJECT (mdi));
}

static void
test_modes (void)
{
	static const GnomeMDIMode modes[] = { GNOME_MDI_NOTEBOOK, GNOME_MDI_TOPLEVEL, GNOME_MDI_MODAL };
	GnomeMDI *mdi = GNOME_MDI (gnome_mdi_new ("test-mdi", "MDI"));
	GnomeMDIGenericChild *child;
	GtkWidget *window;
	guint i;

	gnome_mdi_set_mode (mdi, GNOME_MDI_NOTEBOOK);
	gnome_mdi_open_toplevel (mdi);
	child = gnome_mdi_generic_child_new ("one");
	gnome_mdi_generic_child_set_view_creator (child, view_creator, NULL);
	g_assert_true (gnome_mdi_add_child (mdi, GNOME_MDI_CHILD (child)));
	g_assert_true (gnome_mdi_add_view (mdi, GNOME_MDI_CHILD (child)));
	run_pending ();

	for (i = 0; i < G_N_ELEMENTS (modes); i++) {
		gnome_mdi_set_mode (mdi, modes[i]);
		run_pending ();
		g_assert_cmpuint (g_list_length (GNOME_MDI_CHILD (child)->views), ==, 1);
		g_assert_true (gnome_mdi_get_child_from_view (GNOME_MDI_CHILD (child)->views->data) == GNOME_MDI_CHILD (child));
		g_assert_true (gnome_mdi_find_child (mdi, "one") == GNOME_MDI_CHILD (child));
	}

	gnome_mdi_child_set_name (GNOME_MDI_CHILD (child), "two");
	g_assert_null (gnome_mdi_find_child (mdi, "one"));
	g_assert_true (gnome_mdi_remove_all (mdi, TRUE));

	/* The window that is still open goes with the MDI. */
	window = GTK_WIDGET (gnome_mdi_get_active_window (mdi));
	g_assert_nonnull (window);
	g_object_add_weak_pointer (G_OBJECT (window), (gpointer *) &window);
	gtk_object_destroy (GTK_OBJECT (mdi));
	run_pending ();
	g_assert_null (window);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("test-mdi", argc, argv);

	g_test_add_func ("/mdi/marshal", test_marshal);
	g_test_add_func ("/mdi/refuse", test_refuse);
	g_test_add_func ("/mdi/modes", test_modes);
	return end_session (program);
}
