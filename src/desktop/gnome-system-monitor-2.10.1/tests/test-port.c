#include <config.h>
#include <gtk/gtk.h>
#include "cellrenderer.h"
#include "util.h"

int
main (int argc, char **argv)
{
	GtkCellRenderer *renderer;
	const char *labels[] = { "one", "two" };

	gtk_init (&argc, &argv);

	renderer = procman_cell_renderer_progress_new ();
	g_assert (GTK_IS_CELL_RENDERER (renderer));
	g_object_ref_sink (renderer);
	g_object_unref (renderer);

	PROCMAN_GETTEXT_ARRAY_INIT (labels);
	g_assert_cmpstr (labels[0], ==, "one");
	g_assert_cmpint (PROCMAN_CMP (1, 2), ==, -1);
	g_assert_cmpint (PROCMAN_CMP (2, 2), ==, 0);
	g_assert_cmpint (PROCMAN_CMP (3, 2), ==, 1);

	return 0;
}
