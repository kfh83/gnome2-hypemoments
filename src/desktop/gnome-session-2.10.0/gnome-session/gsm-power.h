/* gsm-power.h - Shutting down and restarting the computer.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, see <https://www.gnu.org/licenses/>.  */

#ifndef GSM_POWER_H
#define GSM_POWER_H

#include <glib.h>

typedef enum {
	GSM_POWER_NONE,
	GSM_POWER_SHUT_DOWN,
	GSM_POWER_RESTART
} GsmPowerAction;

/* A service of the system that controls the power. */
typedef struct {
	/* Whether the user may do this now without giving a password. */
	gboolean (*supports) (GsmPowerAction action);
	/* Starts the action, and returns whether the service accepted it. */
	gboolean (*request)  (GsmPowerAction action);
} GsmPowerService;

extern const GsmPowerService gsm_power_logind;
extern const GsmPowerService gsm_power_gdm;

gboolean gsm_power_supports (GsmPowerAction action);

/* Does nothing for GSM_POWER_NONE. Call this when the session has ended. */
void gsm_power_request (GsmPowerAction action);

#endif /* GSM_POWER_H */
