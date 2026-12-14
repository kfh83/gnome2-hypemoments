/* gsm-power-logind.c - Power control through systemd-logind or elogind.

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

#include <gio/gio.h>

#include "gsm-power.h"

#define TIMEOUT 5000 /* milliseconds */

/* Calls a method of the login manager. Returns NULL without a message when the system doesn't run one. */
static GVariant *
call (const char *method, GVariant *arguments, const GVariantType *reply_type)
{
	g_autoptr (GDBusConnection) bus = NULL;
	g_autoptr (GError) error = NULL;
	GVariant *reply;

	bus = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, NULL);
	if (bus == NULL)
		return NULL;

	reply = g_dbus_connection_call_sync (bus,
					     "org.freedesktop.login1", "/org/freedesktop/login1", "org.freedesktop.login1.Manager",
					     method, arguments, reply_type,
					     G_DBUS_CALL_FLAGS_NONE, TIMEOUT, NULL, &error);
	if (reply == NULL && !g_error_matches (error, G_DBUS_ERROR, G_DBUS_ERROR_SERVICE_UNKNOWN))
		g_warning ("[!] The login manager failed at %s: %s", method, error->message);

	return reply;
}

static gboolean
logind_supports (GsmPowerAction action)
{
	g_autoptr (GVariant) reply = NULL;
	const char *answer;

	reply = call (action == GSM_POWER_RESTART ? "CanReboot" : "CanPowerOff", NULL, G_VARIANT_TYPE ("(s)"));
	if (reply == NULL)
		return FALSE;

	/* "challenge" needs a password, and nobody can give one after the session has ended. */
	g_variant_get (reply, "(&s)", &answer);
	return g_str_equal (answer, "yes");
}

static gboolean
logind_request (GsmPowerAction action)
{
	g_autoptr (GVariant) reply = NULL;

	reply = call (action == GSM_POWER_RESTART ? "Reboot" : "PowerOff", g_variant_new ("(b)", FALSE), NULL);
	return reply != NULL;
}

const GsmPowerService gsm_power_logind = { logind_supports, logind_request };
