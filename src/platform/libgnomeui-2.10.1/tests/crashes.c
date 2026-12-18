/* A program that crashes. With the argument "silent-display" its X server has stopped answering by then. */
#include <signal.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <gdk/gdkx.h>
#include <libgnomeui/libgnomeui.h>

int
main (int argc, char **argv)
{
	gboolean silent = argc > 1 && strcmp (argv[1], "silent-display") == 0;

	gnome_program_init ("crashes", "1.5", LIBGNOMEUI_MODULE, 1, argv, NULL);
	if (silent) {
		int ends[2];

		g_assert_cmpint (socketpair (AF_UNIX, SOCK_STREAM, 0, ends), ==, 0);
		g_assert_cmpint (dup2 (ends[0], ConnectionNumber (GDK_DISPLAY ())), >=, 0);
	}
	raise (SIGSEGV);
	return 0;
}
