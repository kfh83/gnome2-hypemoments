#include <config.h>
#include "libgnomeuiP.h"

gboolean
_gnome_signal_accumulator_allowed (GSignalInvocationHint *hint, GValue *result,
				   const GValue *answer, gpointer data)
{
	gboolean allowed = g_value_get_boolean (answer);

	g_value_set_boolean (result, allowed);
	return allowed;
}
