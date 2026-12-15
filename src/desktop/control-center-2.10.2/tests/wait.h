#ifndef CC_TEST_WAIT_H
#define CC_TEST_WAIT_H

#include <glib.h>

void test_wait (gboolean (*condition) (gpointer data), gpointer data);

#endif /* CC_TEST_WAIT_H */
