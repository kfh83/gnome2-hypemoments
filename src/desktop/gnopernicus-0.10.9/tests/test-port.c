#include <config.h>
#include <glib.h>
#include "SREvent.h"

int
main (void)
{
	SREvent *ev;

	ev = sre_new ();
	g_assert_nonnull (ev);
	ev->type = SR_EVENT_KEY;
	g_assert_cmpint (ev->type, ==, SR_EVENT_KEY);
	sre_release_reference (ev);

	return 0;
}
