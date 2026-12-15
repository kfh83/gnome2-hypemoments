#include <config.h>
#include <gtk/gtk.h>
#include "utils.h"

int
main (int argc, char **argv)
{
	gchar *str;

	gtk_init (&argc, &argv);

	str = util_legible_bytes ("2097152");
	g_assert_cmpstr (str, ==, "2.0 MiB");
	g_free (str);

	str = util_find_program_in_path ("sh", NULL);
	g_assert (str != NULL);
	g_free (str);

	return 0;
}
