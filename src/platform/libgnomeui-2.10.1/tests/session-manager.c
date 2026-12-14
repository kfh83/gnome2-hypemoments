#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <X11/ICE/ICElib.h>
#include <X11/ICE/ICEutil.h>
#include <X11/SM/SMlib.h>
#include "session-manager.h"

static struct {
	int registered, has_restart_command, saved, interactions, cancelled, closed;
} seen;

static Status
register_client (SmsConn connection, SmPointer data, char *previous_id)
{
	if (previous_id != NULL) {
		free (previous_id);
		return False;
	}
	seen.registered++;
	SmsRegisterClientReply (connection, SmsGenerateClientID (connection));
	SmsSaveYourself (connection, SmSaveLocal, False, SmInteractStyleNone, False);
	return True;
}

static void
interact_request (SmsConn connection, SmPointer data, int type)
{
	seen.interactions++;
	SmsInteract (connection);
}

static void
interact_done (SmsConn connection, SmPointer data, Bool cancel)
{
	if (cancel) {
		seen.cancelled++;
		SmsShutdownCancelled (connection);
	}
}

static void
save_yourself_request (SmsConn connection, SmPointer data, int type, Bool shutdown, int style, Bool fast, Bool global)
{
}

static void
save_yourself_phase2_request (SmsConn connection, SmPointer data)
{
}

static void
save_yourself_done (SmsConn connection, SmPointer data, Bool success)
{
	if (++seen.saved < 3)
		/* The first save is the one that follows the registration, and the client cancels the second one. */
		SmsSaveYourself (connection, SmSaveBoth, True, SmInteractStyleAny, False);
	else
		SmsDie (connection);
}

static void
close_connection (SmsConn connection, SmPointer data, int count, char **reasons)
{
	seen.closed++;
	SmFreeReasons (count, reasons);
	SmsCleanUp (connection);
}

static void
set_properties (SmsConn connection, SmPointer data, int count, SmProp **properties)
{
	for (int i = 0; i < count; i++) {
		if (strcmp (properties[i]->name, SmRestartCommand) == 0)
			for (int j = 0; j < properties[i]->num_vals; j++)
				if (strncmp (properties[i]->vals[j].value, "--sm-client-id", properties[i]->vals[j].length) == 0)
					seen.has_restart_command = 1;
		SmFreeProperty (properties[i]);
	}
	free (properties);
}

static void
delete_properties (SmsConn connection, SmPointer data, int count, char **names)
{
	for (int i = 0; i < count; i++)
		free (names[i]);
	free (names);
}

static void
get_properties (SmsConn connection, SmPointer data)
{
}

static Status
new_client (SmsConn connection, SmPointer data, unsigned long *mask, SmsCallbacks *callbacks, char **reason)
{
	*mask = SmsRegisterClientProcMask | SmsInteractRequestProcMask | SmsInteractDoneProcMask |
		SmsSaveYourselfRequestProcMask | SmsSaveYourselfP2RequestProcMask | SmsSaveYourselfDoneProcMask |
		SmsCloseConnectionProcMask | SmsSetPropertiesProcMask | SmsDeletePropertiesProcMask | SmsGetPropertiesProcMask;
	callbacks->register_client.callback = register_client;
	callbacks->interact_request.callback = interact_request;
	callbacks->interact_done.callback = interact_done;
	callbacks->save_yourself_request.callback = save_yourself_request;
	callbacks->save_yourself_phase2_request.callback = save_yourself_phase2_request;
	callbacks->save_yourself_done.callback = save_yourself_done;
	callbacks->close_connection.callback = close_connection;
	callbacks->set_properties.callback = set_properties;
	callbacks->delete_properties.callback = delete_properties;
	callbacks->get_properties.callback = get_properties;
	return True;
}

static Bool
allow_host (char *host)
{
	return True;
}

static void
serve (int count, IceListenObj *listeners)
{
	struct pollfd sockets[8] = { 0 };
	IceAcceptStatus accepted;
	IceConn connection = NULL;
	IceConnectStatus status;
	int i;

	/* A client that never comes or hangs must not keep this process alive. */
	alarm (60);

	for (i = 0; i < count; i++)
		sockets[i] = (struct pollfd) { IceGetListenConnectionNumber (listeners[i]), POLLIN, 0 };
	if (poll (sockets, count, -1) <= 0)
		_exit (1);
	for (i = 0; i < count && connection == NULL; i++)
		if (sockets[i].revents & POLLIN)
			connection = IceAcceptConnection (listeners[i], &accepted);
	if (connection == NULL)
		_exit (1);

	while ((status = IceConnectionStatus (connection)) == IceConnectPending)
		IceProcessMessages (connection, NULL, NULL);
	while (!seen.closed && IceProcessMessages (connection, NULL, NULL) == IceProcessMessagesSuccess)
		;
	IceFreeListenObjs (count, listeners);

	fprintf (stderr, "registered %d, restart command %d, saved %d, interactions %d, cancelled %d, closed %d\n",
		 seen.registered, seen.has_restart_command, seen.saved, seen.interactions, seen.cancelled, seen.closed);
	_exit (seen.registered == 1 && seen.has_restart_command && seen.saved == 3 &&
	       seen.interactions == 2 && seen.cancelled == 1 ? 0 : 1);
}

pid_t
start_session_manager (void)
{
	IceListenObj *listeners;
	char error[256] = "", *addresses;
	int count, i;
	pid_t pid;

	if (!SmsInitialize ("test", "1", new_client, NULL, allow_host, sizeof error, error) ||
	    !IceListenForConnections (&count, &listeners, sizeof error, error) || count > 8) {
		fprintf (stderr, "The session manager can't start: %s\n", error);
		exit (1);
	}
	for (i = 0; i < count; i++)
		IceSetHostBasedAuthProc (listeners[i], allow_host);

	pid = fork ();
	if (pid == 0)
		serve (count, listeners);

	addresses = IceComposeNetworkIdList (count, listeners);
	setenv ("SESSION_MANAGER", addresses, 1);
	free (addresses);
	for (i = 0; i < count; i++)
		close (IceGetListenConnectionNumber (listeners[i]));
	return pid;
}
