#include <config.h>
#include <gtk/gtk.h>
#include "nautilus-burn-drive.h"
#include "nautilus-burn-recorder.h"
#include "nautilus-burn-drive-selection.h"

int
main (int argc, char **argv)
{
	NautilusBurnDrive *img, *copy;
	NautilusBurnRecorder *rec;
	GtkWidget *sel;

	gtk_init (&argc, &argv);

	img = nautilus_burn_drive_get_file_image ();
	g_assert (img != NULL);
	g_assert (img->type == NAUTILUS_BURN_DRIVE_TYPE_FILE);

	copy = nautilus_burn_drive_copy (img);
	g_assert (copy != NULL);
	g_assert (nautilus_burn_drive_equal (img, copy));
	nautilus_burn_drive_free (copy);
	nautilus_burn_drive_free (img);

	rec = nautilus_burn_recorder_new ();
	g_assert (NAUTILUS_BURN_IS_RECORDER (rec));
	g_object_unref (rec);

	sel = nautilus_burn_drive_selection_new ();
	g_assert (NAUTILUS_BURN_IS_DRIVE_SELECTION (sel));
	g_object_ref_sink (sel);
	g_object_unref (sel);

	return 0;
}
