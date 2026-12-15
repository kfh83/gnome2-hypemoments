#include "wait.h"

static gboolean
time_out (gpointer data)
{
	*(gboolean *) data = TRUE;
	return G_SOURCE_REMOVE;
}

static gboolean
wake (gpointer data)
{
	return G_SOURCE_CONTINUE;
}

void
test_wait (gboolean (*condition) (gpointer data), gpointer data)
{
	gboolean late = FALSE;
	guint timer = g_timeout_add_seconds (5, time_out, &late);
	guint poll = g_timeout_add (10, wake, NULL);

	while (!condition (data) && !late)
		g_main_context_iteration (NULL, TRUE);
	g_assert_false (late);
	g_source_remove (poll);
	g_source_remove (timer);
}
