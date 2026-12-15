#include <config.h>
#include <gtk/gtk.h>
#include "vino-url.h"
#include "vino-util.h"
#include <rfb/rfb.h>

int
main (int argc, char **argv)
{
	GtkWidget *url;
	unsigned char challenge[CHALLENGESIZE] = {
		1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16
	};
	unsigned char copy[CHALLENGESIZE];

	gtk_init (&argc, &argv);

	url = vino_url_new ("vnc://localhost:5900", "localhost:5900", "Connect");
	g_assert (VINO_IS_URL (url));
	g_object_ref_sink (url);
	g_object_unref (url);

	memcpy (copy, challenge, CHALLENGESIZE);
	vncEncryptBytes (copy, "secret");
	g_assert (memcmp (copy, challenge, CHALLENGESIZE) != 0);

	return 0;
}
