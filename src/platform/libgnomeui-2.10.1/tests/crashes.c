/* A program that crashes */
#include <signal.h>
#include <libgnomeui/libgnomeui.h>

int
main (int argc, char **argv)
{
	gnome_program_init ("crashes", "1.5", LIBGNOMEUI_MODULE, argc, argv, NULL);
	raise (SIGSEGV);
	return 0;
}
