#include <config.h>
#include <glib.h>
#include <libguile.h>

static void
guile_test_main (void *data, int argc, char **argv)
{
	SCM val;

	(void) data;
	(void) argc;
	(void) argv;

	val = scm_c_eval_string ("(+ 20 22)");
	g_assert_cmpint (scm_to_int (val), ==, 42);
}

int
main (int argc, char **argv)
{
	scm_boot_guile (argc, argv, guile_test_main, NULL);
	return 0;
}
