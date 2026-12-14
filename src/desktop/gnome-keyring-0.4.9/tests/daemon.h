#ifndef TEST_DAEMON_H
#define TEST_DAEMON_H

#include <glib.h>

#include "gnome-keyring.h"

/* Starts a bus without any service. */
void test_bus_start (void);
void test_bus_stop (void);

/* Starts the password service and waits until it is on the bus. Its "login" keyring is unlocked and the default. */
void test_daemon_start (void);
void test_daemon_stop (void);

/* Runs the main loop until the flag is set. */
void test_wait (const gboolean *done);

#define assert_result(expression, expected) g_assert_cmpint ((expression), ==, GNOME_KEYRING_RESULT_##expected)

#endif /* TEST_DAEMON_H */
