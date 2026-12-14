/* A login manager on a bus of its own, so tests never reach the one of the system. */
#ifndef FAKE_LOGIND_H
#define FAKE_LOGIND_H

#include <gio/gio.h>

typedef struct {
	/* the answers to CanPowerOff and CanReboot */
	const char *power_off, *reboot;
	/* Called for PowerOff and Reboot. */
	void (*requested) (const char *method);
} FakeLogind;

/* Starts a bus, and makes it the system bus of this program and of the programs that it starts. */
void fake_logind_start (FakeLogind *logind);
/* Leaves the bus without a login manager. */
void fake_logind_leave (void);
void fake_logind_stop (void);

#endif
