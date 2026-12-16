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
	GError *error = NULL;
	GList *ifaces, *l;
	gboolean saw_lo = FALSE;

	gtk_init (&argc, &argv);

	pix = gdk_pixbuf_new_from_resource ("/org/gnome/netstatus/gnome-netstatus-error.png", NULL);
	g_assert (GDK_IS_PIXBUF (pix));
	g_object_unref (pix);

	g_assert (NETSTATUS_TYPE_STATE != G_TYPE_INVALID);
	g_assert (NETSTATUS_TYPE_ERROR != G_TYPE_INVALID);

	ifaces = netstatus_list_interface_names (&error);
	g_assert_no_error (error);
	g_assert (ifaces != NULL);
	for (l = ifaces; l != NULL; l = l->next) {
		const char *name = l->data;
		g_assert (name != NULL && name[0] != '\0');
		if (g_strcmp0 (name, "lo") == 0)
			saw_lo = TRUE;
	}
	g_assert (saw_lo);
	g_list_free_full (ifaces, g_free);

	iface = netstatus_iface_new ("lo");
	g_assert (NETSTATUS_IS_IFACE (iface));
	icon = netstatus_icon_new (iface);
	g_assert (NETSTATUS_IS_ICON (icon));

	gtk_widget_destroy (icon);
	g_object_unref (iface);

	return 0;
}
