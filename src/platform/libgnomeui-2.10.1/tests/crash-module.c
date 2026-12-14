/* A GTK module for the crash dialog. It prints the text of the dialog and answers it. */
#include <stdio.h>
#include <gtk/gtk.h>

G_MODULE_EXPORT void gtk_module_init (gint *argc, gchar ***argv);

static gboolean
answer (gpointer data)
{
	GList *windows = gtk_window_list_toplevels (), *l;
	gboolean again = TRUE;

	for (l = windows; l; l = l->next)
		if (GTK_IS_MESSAGE_DIALOG (l->data) && gtk_widget_get_mapped (l->data)) {
			g_autofree char *text = NULL;

			g_object_get (l->data, "text", &text, NULL);
			puts (text);
			fflush (stdout);
			gtk_dialog_response (l->data, atoi (g_getenv ("CRASH_RESPONSE")));
			again = FALSE;
		}
	g_list_free (windows);
	return again;
}

void
gtk_module_init (gint *argc, gchar ***argv)
{
	g_timeout_add (20, answer, NULL);
}
