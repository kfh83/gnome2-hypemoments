#include "session.h"

static const char *two[] = { "One", "<Two>", NULL };
static const char *three[] = { "A", "B", "C", NULL };

static void
find_labels (GtkWidget *widget, gpointer text)
{
	if (GTK_IS_LABEL (widget))
		g_string_append_printf (text, "%s|", gtk_label_get_text (GTK_LABEL (widget)));
	else if (GTK_IS_CONTAINER (widget))
		gtk_container_foreach (GTK_CONTAINER (widget), find_labels, text);
}

/* Opens the credits and checks that all their text is there. */
static void
assert_credits (GtkWidget *about, const char *expected)
{
	GList *buttons = gtk_container_get_children (GTK_CONTAINER (GTK_DIALOG (about)->action_area)), *windows, *l;
	g_autoptr (GString) text = g_string_new (NULL);

	for (l = buttons; l; l = l->next)
		if (gtk_dialog_get_response_for_widget (GTK_DIALOG (about), l->data) != GTK_RESPONSE_CLOSE)
			gtk_button_clicked (l->data);
	g_list_free (buttons);

	windows = gtk_window_list_toplevels ();
	for (l = windows; l; l = l->next)
		if (gtk_window_get_transient_for (l->data) == GTK_WINDOW (about)) {
			find_labels (GTK_DIALOG (l->data)->vbox, text);
			gtk_widget_destroy (l->data);
			break;
		}
	g_list_free (windows);
	g_assert_cmpstr (text->str, ==, expected);
}

static GtkWidget *
about_new (void)
{
	return gnome_about_new ("App", "1.0", "(C)", "Comments", two, three, NULL, NULL);
}

static void
test_names (void)
{
	GtkWidget *about = about_new ();

	assert_credits (about, "One\n<Two>|A\nB\nC|Close|");
	gtk_widget_destroy (about);
}

static void
test_remove_names (void)
{
	GtkWidget *about = about_new ();

	g_object_set (about, "authors", NULL, "documenters", NULL, NULL);
	g_object_set (about, "authors", NULL, NULL);
	gtk_widget_destroy (about);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("test-about", argc, argv);

	g_test_add_func ("/about/names", test_names);
	g_test_add_func ("/about/remove-names", test_remove_names);
	return end_session (program);
}
