/* A private message bus that stands in for the system bus, so tests never reach the services of the computer */
#ifndef FAKE_BUS_H
#define FAKE_BUS_H

#include <gio/gio.h>

/* Starts the bus and makes it the system bus of this program and of the programs it starts. Returns a connection for
 * the fake services.
 */
GDBusConnection *fake_bus_start (void);
/* Gives the connection a well-known name. */
void fake_bus_own (GDBusConnection *connection, const char *name);
void fake_bus_stop (GDBusConnection *connection);

#endif
