#include <config.h>

#include <gtk/gtk.h>
#include <libgnomeui/gnome-ui-init.h>

#define ICE_H
#define ice_frozen()
#define ice_thawed()

#define COMMAND_H
static gboolean autosave = FALSE;
static G_GNUC_UNUSED gboolean save_selected = FALSE;
static gboolean logout_prompt = TRUE;

#include "logout.c"

int
main (int argc, char *argv[])
{
	GsmPowerAction power_action;

	gnome_program_init ("logout-test", "0.1",
			    LIBGNOMEUI_MODULE,
			    argc, argv, NULL);

	maybe_display_gui (&power_action);
	g_print ("power action %d\n", power_action);

	return 0;
}
