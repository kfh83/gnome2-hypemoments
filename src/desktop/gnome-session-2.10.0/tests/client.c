/* A client of the session manager that writes what happens to it into the file TEST_LOG.
 * Usage: client <name> [--cancel | --slow] --sm-client-id <id>
 * With --cancel it cancels the first logout. With --slow it takes a second to start. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include <X11/SM/SMlib.h>

static const char *name;
static gboolean cancel, quit;

static void
write_log (const char *event)
{
	FILE *file = fopen (g_getenv ("TEST_LOG"), "a");

	g_assert_nonnull (file);
	fprintf (file, "%s %s\n", name, event);
	fclose (file);
}

static void
interact (SmcConn connection, SmPointer data)
{
	cancel = FALSE;
	SmcInteractDone (connection, True);
	SmcSaveYourselfDone (connection, False);
}

static void
save (SmcConn connection, SmPointer data, int type, Bool shutdown, int style, Bool fast)
{
	write_log (shutdown ? "shutdown" : "save");
	if (shutdown && cancel && SmcInteractRequest (connection, SmDialogNormal, interact, NULL))
		return;
	SmcSaveYourselfDone (connection, True);
}

static void
die (SmcConn connection, SmPointer data)
{
	write_log ("die");
	quit = TRUE;
}

static void
cancelled (SmcConn connection, SmPointer data)
{
	write_log ("cancelled");
}

static void
nothing (SmcConn connection, SmPointer data)
{
}

int
main (int argc, char **argv)
{
	SmcCallbacks callbacks = { { save, NULL }, { die, NULL }, { nothing, NULL }, { cancelled, NULL } };
	SmPropValue *command = g_new (SmPropValue, argc);
	SmProp restart = { (char *) SmRestartCommand, (char *) SmLISTofARRAY8, argc, command };
	SmProp *properties[] = { &restart };
	char *id = NULL, *given;
	char error[256];
	SmcConn connection;
	int i;

	g_assert_cmpint (argc, >=, 4);
	name = argv[1];
	cancel = g_str_equal (argv[2], "--cancel");
	if (g_str_equal (argv[2], "--slow"))
		g_usleep (G_USEC_PER_SEC);
	given = argv[argc - 1];
	connection = SmcOpenConnection (NULL, NULL, SmProtoMajor, SmProtoMinor,
		SmcSaveYourselfProcMask | SmcDieProcMask | SmcSaveCompleteProcMask | SmcShutdownCancelledProcMask,
		&callbacks, given, &id, sizeof error, error);
	if (connection == NULL)
		g_error ("%s", error);

	for (i = 0; i < argc; i++)
		command[i] = (SmPropValue) { strlen (i == argc - 1 ? id : argv[i]), i == argc - 1 ? id : argv[i] };
	SmcSetProperties (connection, 1, properties);
	write_log ("start");
	write_log (g_getenv ("XDG_CONFIG_DIRS"));
	write_log (g_strconcat ("at ", g_getenv ("SESSION_MANAGER"), NULL));

	while (!quit)
		if (IceProcessMessages (SmcGetIceConnection (connection), NULL, NULL) != IceProcessMessagesSuccess)
			return 1;
	SmcCloseConnection (connection, 0, NULL);
	return 0;
}
