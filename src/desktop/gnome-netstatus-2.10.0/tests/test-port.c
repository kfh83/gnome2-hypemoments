#include <config.h>
#include <gtk/gtk.h>
#include "netstatus-iface.h"
#include "netstatus-icon.h"
#include "netstatus-util.h"
#include "netstatus-enums.h"

int
main (int argc, char **argv)
{
	GdkPixbuf *pix;
	NetstatusIface *iface;
	GtkWidget *icon;

	gtk_init (&argc, &argv);

	pix = gdk_pixbuf_new_from_resource ("/org/gnome/netstatus/gnome-netstatus-error.png", NULL);
	g_assert (GDK_IS_PIXBUF (pix));
	g_object_unref (pix);

	g_assert (NETSTATUS_TYPE_STATE != G_TYPE_INVALID);
	g_assert (NETSTATUS_TYPE_ERROR != G_TYPE_INVALID);

	iface = netstatus_iface_new ("lo");
	g_assert (NETSTATUS_IS_IFACE (iface));
	icon = netstatus_icon_new (iface);
	g_assert (NETSTATUS_IS_ICON (icon));

	gtk_widget_destroy (icon);
	g_object_unref (iface);

	return 0;
}
