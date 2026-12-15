/* Waiting in tests for something that the main loop or another process brings about */
#ifndef WAIT_H
#define WAIT_H

#include <glib.h>

/* Runs the main loop until the condition holds, or fails the test after a few seconds. */
void test_wait (gboolean (*condition) (gpointer data), gpointer data);

#endif
