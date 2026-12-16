#include <glib.h>
#include <gtk/gtk.h>
#include <gtkmozembed.h>
#include <stdlib.h>
#include <string.h>

static gboolean got_title = FALSE;
static gboolean got_stop = FALSE;
static char *page_title = NULL;

static void
on_title_changed (GtkMozEmbed *embed, gpointer data)
{
	(void) data;
	g_free (page_title);
	page_title = gtk_moz_embed_get_title (embed);
	if (page_title && strcmp (page_title, "Hello Gecko") == 0)
		got_title = TRUE;
}

static void
on_net_stop (GtkMozEmbed *embed, gpointer data)
{
	(void) embed;
	(void) data;
	got_stop = TRUE;
	gtk_main_quit ();
}

static gboolean
on_timeout (gpointer data)
{
	(void) data;
	gtk_main_quit ();
	return FALSE;
}

int
main (int argc, char **argv)
{
	const char *folder;
	char *profile_dir;
	char *html_path;
	char *uri;
	GtkWidget *win;
	GtkWidget *embed;
	GError *err = NULL;

	gtk_init (&argc, &argv);

	folder = g_getenv ("TEST_FOLDER");
	g_assert_nonnull (folder);

	profile_dir = g_build_filename (folder, "profile", NULL);
	g_assert_cmpint (g_mkdir_with_parents (profile_dir, 0700), ==, 0);
	gtk_moz_embed_set_profile_path (profile_dir, "test");

	html_path = g_build_filename (folder, "index.html", NULL);
	g_assert_true (g_file_set_contents (
		html_path,
		"<html><head><title>Hello Gecko</title></head><body><h1>OK</h1></body></html>",
		-1, &err));
	g_assert_no_error (err);

	uri = g_filename_to_uri (html_path, NULL, &err);
	g_assert_no_error (err);

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	embed = gtk_moz_embed_new ();
	gtk_container_add (GTK_CONTAINER (win), embed);

	g_signal_connect (embed, "title", G_CALLBACK (on_title_changed), NULL);
	g_signal_connect (embed, "net_stop", G_CALLBACK (on_net_stop), NULL);

	gtk_widget_show_all (win);
	gtk_moz_embed_load_url (GTK_MOZ_EMBED (embed), uri);

	g_timeout_add_seconds (15, on_timeout, NULL);
	gtk_main ();

	g_assert_true (got_stop);
	g_assert_true (got_title);
	g_assert_cmpstr (page_title, ==, "Hello Gecko");

	gtk_widget_destroy (win);
	g_free (page_title);
	g_free (uri);
	g_free (html_path);
	g_free (profile_dir);
	return 0;
}
