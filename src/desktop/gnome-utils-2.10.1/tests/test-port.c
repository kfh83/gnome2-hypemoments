#include <config.h>
#include <gtk/gtk.h>
#include "screenshot-shadow.h"
#include "gnome-egg-xfer-dialog.h"

int
main (int argc, char **argv)
{
	GdkPixbuf *src, *shadowed, *empty_jar, *full_jar;
	GtkWidget *xfer;

	gtk_init (&argc, &argv);

	empty_jar = gdk_pixbuf_new_from_resource ("/org/gnome/screenshot/progress-jar-empty.png", NULL);
	full_jar = gdk_pixbuf_new_from_resource ("/org/gnome/screenshot/progress-jar-full.png", NULL);
	g_assert (GDK_IS_PIXBUF (empty_jar));
	g_assert (GDK_IS_PIXBUF (full_jar));
	g_object_unref (empty_jar);
	g_object_unref (full_jar);

	src = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, 32, 32);
	gdk_pixbuf_fill (src, 0x336699ff);
	shadowed = screenshot_add_shadow (src);
	g_assert (GDK_IS_PIXBUF (shadowed));
	g_assert_cmpint (gdk_pixbuf_get_width (shadowed), >, 32);
	g_object_unref (shadowed);
	g_object_unref (src);

	xfer = gnome_egg_xfer_dialog_new ("Saving", "Saving screenshot",
					  "from", "to", 1, 1024, FALSE);
	g_assert (GTK_IS_DIALOG (xfer));
	gtk_widget_destroy (xfer);

	return 0;
}
