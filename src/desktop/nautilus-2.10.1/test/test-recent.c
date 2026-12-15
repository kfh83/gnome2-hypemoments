#include <config.h>
#include <bonobo/bonobo-main.h>
#include <gtk/gtk.h>
#include <libgnomevfs/gnome-vfs-init.h>
#include <libnautilus-private/nautilus-directory-metafile.h>
#include <libnautilus-private/nautilus-file-attributes.h>
#include <libnautilus-private/nautilus-global-preferences.h>
#include <libnautilus-private/nautilus-recent.h>

static void
mark_ready (NautilusFile *file, gpointer data)
{
	gboolean *ready = data;
	*ready = TRUE;
}

/* A file with its MIME type known, as it is when Nautilus opens it. */
static NautilusFile *
get_loaded_file (const char *uri)
{
	NautilusFile *file = nautilus_file_get (uri);
	gboolean ready = FALSE;

	nautilus_file_call_when_ready (file, NAUTILUS_FILE_ATTRIBUTE_MIME_TYPE, mark_ready, &ready);
	while (!ready)
		g_main_context_iteration (NULL, TRUE);
	return file;
}

static void
test_add_local_file (void)
{
	char *path = g_build_filename (g_get_home_dir (), "notes.txt", NULL);
	char *uri = g_filename_to_uri (path, NULL, NULL);
	g_assert_true (g_file_set_contents (path, "Some notes\n", -1, NULL));
	NautilusFile *file = get_loaded_file (uri);

	nautilus_recent_add_file (file, NULL);

	GtkRecentInfo *info = gtk_recent_manager_lookup_item (gtk_recent_manager_get_default (), uri, NULL);
	g_assert_nonnull (info);
	g_assert_cmpstr (gtk_recent_info_get_mime_type (info), ==, "text/plain");
	const char *exec;
	g_assert_true (gtk_recent_info_get_application_info (info, g_get_application_name (), &exec, NULL, NULL));
	/* GLib puts the URI in place of %u when it reads the command back. */
	char *expected_exec = g_strconcat ("gnome-open ", uri, NULL);
	g_assert_cmpstr (exec, ==, expected_exec);
	g_free (expected_exec);
	gtk_recent_info_unref (info);

	nautilus_file_unref (file);
	g_free (uri);
	g_free (path);
}

static void
test_skip_uri_without_vfs_method (void)
{
	const char *uri = "no-such-method:///notes.txt";
	NautilusFile *file = nautilus_file_get (uri);

	nautilus_recent_add_file (file, NULL);

	g_assert_false (gtk_recent_manager_has_item (gtk_recent_manager_get_default (), uri));
	nautilus_file_unref (file);
}

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);
	g_test_init (&argc, &argv, NULL);
	g_set_application_name ("test-recent");
	gnome_vfs_init ();
	g_assert_true (bonobo_init (&argc, argv));
	/* Metadata is read in this process, as in the self-checks, instead of through an activated server. */
	nautilus_directory_use_self_contained_metafile_factory ();
	nautilus_global_preferences_init ();

	g_test_add_func ("/recent/add-local-file", test_add_local_file);
	g_test_add_func ("/recent/skip-uri-without-vfs-method", test_skip_uri_without_vfs_method);
	return g_test_run ();
}
