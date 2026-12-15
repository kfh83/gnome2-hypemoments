#include <config.h>
#include <string.h>
#include <gtk/gtk.h>
#include "md5-utils.h"
#include "bugzilla.h"
#include "cell-renderer-uri.h"

gboolean
open_mostfreq_bug (const char *path_str)
{
	(void) path_str;
	return FALSE;
}

int
main (int argc, char **argv)
{
	/* MD5("abc") = 900150983cd24fb0d6963f7d28e17f72 */
	static const guchar expected[16] = {
		0x90, 0x01, 0x50, 0x98, 0x3c, 0xd2, 0x4f, 0xb0,
		0xd6, 0x96, 0x3f, 0x7d, 0x28, 0xe1, 0x7f, 0x72
	};
	guchar digest[16];
	GtkCellRenderer *renderer;

	gtk_init (&argc, &argv);

	md5_get_digest ("abc", 3, digest);
	g_assert_cmpmem (digest, 16, expected, 16);

	renderer = cell_renderer_uri_new ();
	g_assert (GTK_IS_CELL_RENDERER (renderer));
	g_object_ref_sink (renderer);
	g_object_unref (renderer);

	return 0;
}
