#include <config.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <gio/gio.h>
#include "gvm.h"

int
main (int argc, char **argv)
{
	gtk_init (&argc, &argv);

	/* Verify single-instance selection acquisition on private Xvfb */
	g_assert_true (gvm_get_clipboard ());
	g_assert_false (gvm_get_clipboard ());

	/* Verify GIO GVolumeMonitor backend initializes cleanly */
	GVolumeMonitor *mon = g_volume_monitor_get ();
	g_assert_nonnull (mon);
	g_object_unref (mon);

	return 0;
}
