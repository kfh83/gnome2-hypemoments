/* Battery readings from UPower, with a fake UPower on a private bus */

#include <config.h>

#include "fake-bus.h"
#include "wait.h"
#include "upower-skeletons.h"
#include "upower.h"

static GDBusConnection *connection;
static FakeUPower *service;
static FakeUPowerDevice *battery;

static void
export (void)
{
	g_autoptr (GError) error = NULL;

	service = fake_upower_skeleton_new ();
	battery = fake_upower_device_skeleton_new ();
	g_assert_true (g_dbus_interface_skeleton_export (G_DBUS_INTERFACE_SKELETON (service), connection,
	                                                 "/org/freedesktop/UPower", &error));
	g_assert_true (g_dbus_interface_skeleton_export (G_DBUS_INTERFACE_SKELETON (battery), connection,
	                                                 "/org/freedesktop/UPower/devices/DisplayDevice", &error));
	fake_upower_set_on_battery (service, TRUE);
	fake_upower_device_set_is_present (battery, TRUE);
	fake_upower_device_set_percentage (battery, 42.4);
	fake_upower_device_set_state (battery, 2);
	fake_upower_device_set_time_to_empty (battery, 3600);
	fake_upower_device_set_time_to_full (battery, 1800);
	fake_upower_device_set_warning_level (battery, 1);
	fake_bus_own (connection, "org.freedesktop.UPower");
}

static gboolean
reads (gpointer data)
{
	const BatteryStatus *wanted = data;
	BatteryStatus status = { 0 };

	upower_read (&status);
	return status.present == wanted->present && status.on_ac_power == wanted->on_ac_power
	       && status.charging == wanted->charging && status.state == wanted->state
	       && status.minutes == wanted->minutes && status.percent == wanted->percent;
}

static void
test_readings (void)
{
	BatteryStatus status = { 0 };
	BatteryStatus wanted = { .present = TRUE, .on_ac_power = FALSE, .state = BATTERY_HIGH, .minutes = 60, .percent = 42 };

	/* Without the service, no battery is present and the computer counts as plugged in. */
	upower_start ();
	upower_read (&status);
	g_assert_false (status.present);
	g_assert_true (status.on_ac_power);

	/* The service may start after the applet. */
	export ();
	test_wait (reads, &wanted);

	fake_upower_device_set_warning_level (battery, 3);
	wanted.state = BATTERY_LOW;
	test_wait (reads, &wanted);
	fake_upower_device_set_warning_level (battery, 4);
	wanted.state = BATTERY_CRITICAL;
	test_wait (reads, &wanted);
	fake_upower_device_set_warning_level (battery, 5);
	test_wait (reads, &wanted);

	/* While charging, the time is the time until full. */
	fake_upower_set_on_battery (service, FALSE);
	fake_upower_device_set_state (battery, 1);
	wanted = (BatteryStatus) { .present = TRUE, .on_ac_power = TRUE, .charging = TRUE, .state = BATTERY_CHARGING,
	                           .minutes = 30, .percent = 42 };
	test_wait (reads, &wanted);
	fake_upower_device_set_state (battery, 5);
	test_wait (reads, &wanted);

	/* An unknown time is -1. */
	fake_upower_device_set_time_to_full (battery, 0);
	wanted.minutes = -1;
	test_wait (reads, &wanted);

	upower_stop ();
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	connection = fake_bus_start ();
	g_test_add_func ("/battery/readings", test_readings);
	return g_test_run ();
}
