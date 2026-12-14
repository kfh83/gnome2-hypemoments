/* gsm-power.c - Shutting down and restarting the computer.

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

#include <config.h>

#include "gsm-power.h"

/* The first one that supports an action gets the request. */
static const GsmPowerService *const services[] = { &gsm_power_logind, &gsm_power_gdm };

gboolean
gsm_power_supports (GsmPowerAction action)
{
	gsize i;

	for (i = 0; i < G_N_ELEMENTS (services); i++)
		if (services[i]->supports (action))
			return TRUE;

	return FALSE;
}

void
gsm_power_request (GsmPowerAction action)
{
	gsize i;

	if (action == GSM_POWER_NONE)
		return;

	for (i = 0; i < G_N_ELEMENTS (services); i++)
		if (services[i]->supports (action) && services[i]->request (action))
			return;

	g_warning ("[!] No service of the system can %s the computer.", action == GSM_POWER_RESTART ? "restart" : "shut down");
}
