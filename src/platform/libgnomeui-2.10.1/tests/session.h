/* Starting and ending a test program */
#ifndef SESSION_H
#define SESSION_H

#include <libbonoboui.h>
#include <libgnomeui/libgnomeui.h>

static inline GnomeProgram *
start_session (const char *name, int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	return gnome_program_init (name, "1", LIBGNOMEUI_MODULE, argc, argv,
				   LIBGNOMEUI_PARAM_CRASH_DIALOG, FALSE,
				   GNOME_PARAM_APP_DATADIR, "/usr/share", NULL);
}

static inline void
run_pending (void)
{
	while (gtk_events_pending ())
		gtk_main_iteration ();
}

static inline int
end_session (GnomeProgram *program)
{
	int result = g_test_run ();

	run_pending ();
	g_object_unref (program);
	g_assert_cmpint (bonobo_ui_debug_shutdown (), ==, 0);
	return result;
}

#endif
