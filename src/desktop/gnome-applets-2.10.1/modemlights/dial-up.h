#ifndef __DIAL_UP_H
#define __DIAL_UP_H

#include <gio/gio.h>

G_BEGIN_DECLS

typedef enum {
	DIAL_UP_MISSING, /* no connection is configured */
	DIAL_UP_DISCONNECTED,
	DIAL_UP_CONNECTING,
	DIAL_UP_CONNECTED
} DialUpState;

/* NetworkManager's connection through a modem or to a provider that asks for a login */
#define TYPE_DIAL_UP (dial_up_get_type ())
G_DECLARE_FINAL_TYPE (DialUp, dial_up, DIAL, UP, GObject)

/* Starts to follow NetworkManager in the background. The signal "changed" tells that the state is different. */
DialUp *dial_up_new (void);

DialUpState dial_up_get_state (DialUp *dial_up);

/* The seconds since the connection came up, or -1 when it was up before this object existed. */
gint64 dial_up_get_seconds (DialUp *dial_up);

/* The UUID of the configured connection, or NULL. */
char *dial_up_get_uuid (DialUp *dial_up);

/* Both ask NetworkManager and hand its refusal to the signal "failed", as a text for the user. */
void dial_up_connect (DialUp *dial_up);
void dial_up_disconnect (DialUp *dial_up);

G_END_DECLS

#endif /* __DIAL_UP_H */
