/* Threads that use the MIME database while it loads. */
#include <config.h>
#include <glib.h>
#include <libgnomevfs/gnome-vfs-mime.h>
#include <libgnomevfs/gnome-vfs-mime-utils.h>

#define THREADS 8
#define ROUNDS 150

static int started;

static gpointer
use_database (gpointer data)
{
	gboolean by_name = GPOINTER_TO_INT (data);

	/* All threads reach the unloaded database together. */
	while (!g_atomic_int_get (&started))
		g_thread_yield ();
	if (by_name)
		g_assert_cmpstr (gnome_vfs_mime_type_from_name_or_default ("page.html", NULL), ==, "text/html");
	else
		g_assert_cmpint (gnome_vfs_mime_type_get_equivalence ("text/html", "text/plain"), ==, GNOME_VFS_MIME_PARENT);
	return NULL;
}

static void
test_load (void)
{
	int round, i;

	for (round = 0; round < ROUNDS; round++) {
		GThread *threads[THREADS];

		gnome_vfs_mime_shutdown ();
		g_atomic_int_set (&started, 0);
		for (i = 0; i < THREADS; i++)
			threads[i] = g_thread_new ("mime", use_database, GINT_TO_POINTER (i % 2));
		g_atomic_int_set (&started, 1);
		for (i = 0; i < THREADS; i++)
			g_thread_join (threads[i]);
	}
}

static void
test_equal (void)
{
	g_assert_true (gnome_vfs_mime_type_is_equal ("text/plain", "text/plain"));
	g_assert_false (gnome_vfs_mime_type_is_equal ("text/plain", "text/html"));
	g_assert_cmpint (gnome_vfs_mime_type_get_equivalence ("text/plain", "text/plain"), ==, GNOME_VFS_MIME_IDENTICAL);
	g_assert_cmpint (gnome_vfs_mime_type_get_equivalence ("text/plain", "image/png"), ==, GNOME_VFS_MIME_UNRELATED);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/mime-threads/load", test_load);
	g_test_add_func ("/mime-threads/equal", test_equal);
	return g_test_run ();
}
