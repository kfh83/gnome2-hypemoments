#ifndef UPOWER_H
#define UPOWER_H

#include "battstat.h"

/* Starts to follow the batteries through the UPower service. */
void upower_start (void);
void upower_stop (void);

/* Fills in what UPower said last. Without the service, or until it has answered, no battery is present and the
 * computer counts as plugged in.
 */
void upower_read (BatteryStatus *status);

#endif
