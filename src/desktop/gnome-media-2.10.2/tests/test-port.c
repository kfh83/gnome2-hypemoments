#include <config.h>
#include <gtk/gtk.h>
#include <gst/gst.h>
#include <profiles/gnome-media-profiles.h>
#include "gtkled.h"
#include "gtkledbar.h"

int
main (int argc, char **argv)
{
	GConfClient *client;
	GtkWidget *led, *bar;
	GstElement *pipe;

	gtk_init (&argc, &argv);
	gst_init (&argc, &argv);

	client = gconf_client_get_default ();
	gnome_media_profiles_init (client);
	g_object_unref (client);

	led = gtk_led_new ();
	g_assert (GTK_IS_LED (led));
	g_object_ref_sink (led);
	g_object_unref (led);

	bar = led_bar_new (10, 0);
	g_assert (IS_LEDBAR (bar));
	g_object_ref_sink (bar);
	g_object_unref (bar);

	pipe = gst_parse_launch ("audiotestsrc num-buffers=1 ! fakesink", NULL);
	g_assert (pipe != NULL);
	gst_object_unref (pipe);

	return 0;
}
