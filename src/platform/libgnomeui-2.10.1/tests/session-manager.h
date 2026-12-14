/* A session manager for one client */
#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <sys/types.h>

/* Starts it in a process of its own, and points this process to it. The program must call this before anything else.
 *
 * It asks the client to save and end the session, lets it ask the user, and cancels the end when the client says so.
 * Then it asks once more. The process ends with status 0 when the client did its part of all that. */
pid_t start_session_manager (void);

#endif
