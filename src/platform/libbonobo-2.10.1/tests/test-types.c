/* Types that several threads ask for at the same time. */
#include <libbonobo.h>

#define NUM_THREADS 8

static int waiting;

static gpointer
get_types (gpointer data)
{
	GType *types = data;

	/* All the threads start at once. */
	g_atomic_int_add (&waiting, -1);
	while (g_atomic_int_get (&waiting) > 0)
		;

	types[0] = bonobo_corba_any_get_type ();
	types[1] = bonobo_corba_typecode_get_type ();
	types[2] = bonobo_corba_exception_get_type ();
	types[3] = bonobo_unknown_get_type ();
	types[4] = bonobo_stream_mem_get_type ();
	types[5] = bonobo_event_source_get_type ();
	types[6] = bonobo_property_bag_get_type ();
	return NULL;
}

int
main (int argc, char **argv)
{
	GThread *threads[NUM_THREADS];
	GType types[NUM_THREADS][7];
	guint i, j;

	if (!bonobo_init (&argc, argv))
		g_error ("Could not initialize Bonobo");

	waiting = NUM_THREADS;
	for (i = 0; i < NUM_THREADS; i++)
		threads[i] = g_thread_new ("types", get_types, types[i]);
	for (i = 0; i < NUM_THREADS; i++)
		g_thread_join (threads[i]);

	for (i = 0; i < NUM_THREADS; i++)
		for (j = 0; j < G_N_ELEMENTS (types[i]); j++) {
			g_assert (types[i][j] != 0);
			g_assert (types[i][j] == types[0][j]);
		}

	return bonobo_debug_shutdown ();
}
