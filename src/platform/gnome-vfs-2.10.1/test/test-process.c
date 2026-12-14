/* Child processes whose end is reported through the main loop. */
#include <sys/wait.h>

#include <libgnomevfs/gnome-vfs-process.h>

static int exit_status = -1;

static void
ended (GnomeVFSProcess *process, gint status, gpointer data)
{
	exit_status = status;
	g_main_loop_quit (data);
}

static void
test_exit_status (void)
{
	const char *const argv[] = { "sh", "-c", "exit 3", NULL };
	GMainLoop *loop = g_main_loop_new (NULL, FALSE);
	GnomeVFSProcess *process;

	process = _gnome_vfs_process_new ("sh", argv, GNOME_VFS_PROCESS_USEPATH, NULL, NULL, ended, loop);
	g_assert_nonnull (process);
	g_main_loop_run (loop);

	g_assert_true (WIFEXITED (exit_status));
	g_assert_cmpint (WEXITSTATUS (exit_status), ==, 3);
	_gnome_vfs_process_free (process);
	g_main_loop_unref (loop);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	_gnome_vfs_process_init ();
	g_test_add_func ("/process/exit-status", test_exit_status);
	return g_test_run ();
}
