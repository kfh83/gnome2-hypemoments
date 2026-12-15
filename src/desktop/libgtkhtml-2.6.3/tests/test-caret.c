#include "helpers/test-document.h"

static void
caret_notify_cb (GObject *object, GParamSpec *pspec, gpointer user_data)
{
	gint *count = user_data;

	(*count)++;
}

static void
test_caret_property_per_view (void)
{
	GtkWidget *view1 = html_view_new ();
	GtkWidget *view2 = html_view_new ();
	gboolean enabled1 = TRUE;
	gboolean enabled2 = TRUE;
	gint notifies = 0;

	g_object_ref_sink (view1);
	g_object_ref_sink (view2);

	g_object_get (view1, "caret-enabled", &enabled1, NULL);
	g_object_get (view2, "caret-enabled", &enabled2, NULL);
	g_assert_false (enabled1);
	g_assert_false (enabled2);

	g_signal_connect (view1, "notify::caret-enabled", G_CALLBACK (caret_notify_cb), &notifies);
	g_object_set (view1, "caret-enabled", TRUE, NULL);
	g_assert_cmpint (notifies, ==, 1);

	g_object_get (view1, "caret-enabled", &enabled1, NULL);
	g_object_get (view2, "caret-enabled", &enabled2, NULL);
	g_assert_true (enabled1);
	g_assert_false (enabled2);

	g_signal_emit_by_name (view1, "toggle-cursor");
	g_assert_cmpint (notifies, ==, 2);
	g_object_get (view1, "caret-enabled", &enabled1, NULL);
	g_assert_false (enabled1);

	gtk_object_destroy (GTK_OBJECT (view1));
	gtk_object_destroy (GTK_OBJECT (view2));
	g_object_unref (view1);
	g_object_unref (view2);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/caret/property-per-view", test_caret_property_per_view);
	return g_test_run ();
}
