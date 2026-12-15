#ifndef CC_TEST_FAKE_LOGIND_H
#define CC_TEST_FAKE_LOGIND_H

#include <gio/gio.h>

typedef struct {
	const char *can_suspend;
	gboolean suspend_called;
	gboolean interactive;
	gboolean fail_suspend;
} FakeLogind;

void fake_logind_start (FakeLogind *logind);
void fake_logind_leave (void);
void fake_logind_stop  (void);

#endif /* CC_TEST_FAKE_LOGIND_H */
