#include <config.h>

#include <gio/gio.h>

#include "upower.h"

#define UPOWER_NAME "org.freedesktop.UPower"

/* Values of the interface org.freedesktop.UPower.Device */
enum {
	DEVICE_CHARGING = 1,
	DEVICE_PENDING_CHARGE = 5
};
enum {
	WARNING_LOW = 3,
	WARNING_CRITICAL = 4,
	WARNING_ACTION = 5
};

static GCancellable *cancellable;
static GDBusProxy *service; /* says whether the computer is plugged in */
static GDBusProxy *battery; /* stands for all batteries of the computer together */

static void
proxy_ready (GObject *source, GAsyncResult *result, gpointer data)
{
	GDBusProxy **place = data;
	g_autoptr (GError) error = NULL;
	GDBusProxy *proxy = g_dbus_proxy_new_for_bus_finish (result, &error);

	if (proxy)
		*place = proxy;
	else if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
		g_warning ("[!] Could not reach UPower: %s", error->message);
}

void
upower_start (void)
{
	if (cancellable)
		return;

	cancellable = g_cancellable_new ();
	g_dbus_proxy_new_for_bus (G_BUS_TYPE_SYSTEM, G_DBUS_PROXY_FLAGS_NONE, NULL, UPOWER_NAME,
	                          "/org/freedesktop/UPower", UPOWER_NAME,
	                          cancellable, proxy_ready, &service);
	g_dbus_proxy_new_for_bus (G_BUS_TYPE_SYSTEM, G_DBUS_PROXY_FLAGS_NONE, NULL, UPOWER_NAME,
	                          "/org/freedesktop/UPower/devices/DisplayDevice", UPOWER_NAME ".Device",
	                          cancellable, proxy_ready, &battery);
}

void
upower_stop (void)
{
	if (!cancellable)
		return;

	g_cancellable_cancel (cancellable);
	g_clear_object (&cancellable);
	g_clear_object (&service);
	g_clear_object (&battery);
}

/* Reads a property of the given type. Leaves the value alone when the service isn't running. */
static void
read_property (GDBusProxy *proxy, const char *name, const char *type, gpointer value)
{
	g_autoptr (GVariant) property = proxy ? g_dbus_proxy_get_cached_property (proxy, name) : NULL;

	if (property && g_variant_is_of_type (property, G_VARIANT_TYPE (type)))
		g_variant_get (property, type, value);
}

void
upower_read (BatteryStatus *status)
{
	gboolean on_battery = FALSE, present = FALSE;
	double percentage = 0;
	guint32 state = 0, warning = 0;
	gint64 seconds = 0;

	read_property (service, "OnBattery", "b", &on_battery);
	read_property (battery, "IsPresent", "b", &present);
	read_property (battery, "Percentage", "d", &percentage);
	read_property (battery, "State", "u", &state);
	read_property (battery, "WarningLevel", "u", &warning);

	status->present = present;
	status->on_ac_power = !on_battery;
	status->charging = state == DEVICE_CHARGING || state == DEVICE_PENDING_CHARGE;
	status->percent = (gint) (percentage + 0.5);
	read_property (battery, status->charging ? "TimeToFull" : "TimeToEmpty", "x", &seconds);
	status->minutes = seconds > 0 ? (gint) (seconds / 60) : -1;

	if (status->charging)
		status->state = BATTERY_CHARGING;
	else if (warning == WARNING_CRITICAL || warning == WARNING_ACTION)
		status->state = BATTERY_CRITICAL;
	else if (warning == WARNING_LOW)
		status->state = BATTERY_LOW;
	else
		status->state = BATTERY_HIGH;
}
