/* Types that several threads ask for at the same time. */
#include <libgnomevfs/gnome-vfs.h>
#include <libgnomevfs/gnome-vfs-address.h>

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

	types[0] = gnome_vfs_file_info_get_type ();
	types[1] = gnome_vfs_volume_get_type ();
	types[2] = gnome_vfs_drive_get_type ();
	types[3] = gnome_vfs_address_get_type ();
	return NULL;
}

int
main (int argc, char **argv)
{
	GThread *threads[NUM_THREADS];
	GType types[NUM_THREADS][4];
	guint i, j;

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
	return 0;
}
