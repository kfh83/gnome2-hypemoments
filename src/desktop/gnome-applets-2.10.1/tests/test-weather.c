/* Weather updates, read from files in place of the weather services */

#include <config.h>

#include <string.h>
#include <glib/gstdio.h>
#include <libgnomevfs/gnome-vfs.h>

#include "weather.h"

/* A place with a station, a zone and a radar, and one with only coordinates. Both lie at Pittsburgh. */
#define CODE "KPIT"
#define COORDINATES "40-30-14N 080-15-59W"
/* The coordinates as met.no gets them */
#define METNO_QUERY "?lat=40.5039&lon=-80.2664"

static GMainLoop *loop;
static gint32 finished;

void
update_finish (WeatherInfo *info)
{
	finished++;
	g_main_loop_quit (loop);
}

/* Starts an update of a new record and waits for it to finish. */
static WeatherInfo *
fetch (GWeatherApplet *applet, const char *zone, const char *radar)
{
	WeatherLocation *location = weather_location_new ("Pittsburgh", CODE, zone, radar, COORDINATES);
	gint32 before = finished;

	g_assert_true (weather_info_new (applet, location));
	weather_location_free (location);
	if (finished == before)
		g_main_loop_run (loop);
	g_assert_cmpint (finished, ==, before + 1);
	g_assert_false (applet->gweather_info->requests_pending);
	return applet->gweather_info;
}

static GWeatherApplet *
new_applet (void)
{
	GWeatherApplet *applet = g_new0 (GWeatherApplet, 1);

	applet->gweather_pref.temperature_unit = TEMP_UNIT_CENTIGRADE;
	return applet;
}

static void
test_report (void)
{
	g_autofree GWeatherApplet *applet = new_applet ();
	WeatherInfo *info = fetch (applet, "------", "---");
	struct tm time;

	g_assert_true (info->valid);
	g_assert_cmpint (info->wind, ==, WIND_VARIABLE);
	g_assert_cmpint (info->windspeed, ==, 3);
	g_assert_cmpfloat_with_epsilon (info->temp, TEMP_C_TO_F (14), 1e-9);
	/* The report gives no dew point. */
	g_assert_cmpfloat (info->dew, ==, -1000.0);
	g_assert_cmpint (info->sky, ==, SKY_OVERCAST);
	g_assert_true (info->cond.significant);
	g_assert_cmpint (info->cond.phenomenon, ==, PHENOMENON_RAIN);
	g_assert_cmpint (info->cond.qualifier, ==, QUALIFIER_LIGHT);
	g_assert_null (info->radar);

	gmtime_r (&info->update, &time);
	g_assert_cmpint (time.tm_mday, ==, 14);
	g_assert_cmpint (time.tm_hour, ==, 23);
	g_assert_cmpint (time.tm_min, ==, 51);
	weather_info_free (info);
}

static void
test_zone (void)
{
	g_autofree GWeatherApplet *applet = new_applet ();
	WeatherInfo *info = fetch (applet, "PAZ021", "---");

	/* Each period gets its name on a line of its own, and the header before the first period goes. */
	g_assert_cmpstr (info->forecast, ==, " \n \nTONIGHT\nRain. Lows 40.\n\n \nTUESDAY\nSnow.\n  \n");
	weather_info_free (info);
}

static void
test_metno (void)
{
	g_autofree GWeatherApplet *applet = new_applet ();
	WeatherInfo *info = fetch (applet, "------", "---");

	/* A day is named by the six-hour period nearest to noon. Periods that don't start at 0, 6, 12 or 18 o'clock UTC
	 * don't count, and a day without periods is left out.
	 */
	g_assert_cmpstr (info->forecast, ==, "[!] Forecast from MET Norway\n"
	                 "\n[!] Monday: Overcast, 3\302\260C to 9\302\260C, 1.7 mm"
	                 "\n[!] Tuesday: Clear Sky, -4\302\260C to 1\302\260C");
	weather_info_free (info);
}

static void
test_radar (void)
{
	g_autofree GWeatherApplet *applet = new_applet ();
	WeatherInfo *info;

	applet->gweather_pref.radar_enabled = TRUE;
	info = fetch (applet, "------", "KPBZ");
	g_assert_nonnull (info->radar);
	G_GNUC_BEGIN_IGNORE_DEPRECATIONS
	g_assert_cmpint (gdk_pixbuf_animation_get_width (info->radar), ==, 1);
	G_GNUC_END_IGNORE_DEPRECATIONS
	weather_info_free (info);
}

/* Keeps the warnings that the downloads give, which come in the order that the downloads finish */
static void
keep_warning (const char *domain, GLogLevelFlags level, const char *message, gpointer data)
{
	g_ptr_array_add (data, g_strdup (message));
}

static void
test_missing (void)
{
	static const char *const expected[] = { "*weather report for KPIT*", "*forecast for PAZ021*", "*radar map*" };
	g_autofree GWeatherApplet *applet = new_applet ();
	g_autoptr (GPtrArray) warnings = g_ptr_array_new_with_free_func (g_free);

	/* The update still finishes when the files are missing, with one warning for each file. */
	applet->gweather_pref.radar_enabled = TRUE;
	GLogLevelFlags fatal = g_log_set_always_fatal (G_LOG_FATAL_MASK | G_LOG_LEVEL_CRITICAL);
	guint handler = g_log_set_handler (G_LOG_DOMAIN, G_LOG_LEVEL_WARNING, keep_warning, warnings);
	WeatherInfo *info = fetch (applet, "PAZ021", "KPBZ");

	g_log_remove_handler (G_LOG_DOMAIN, handler);
	g_log_set_always_fatal (fatal);
	g_assert_cmpuint (warnings->len, ==, G_N_ELEMENTS (expected));
	for (gsize i = 0; i < G_N_ELEMENTS (expected); i++) {
		gsize matches = 0;

		for (guint j = 0; j < warnings->len; j++)
			if (g_pattern_match_simple (expected[i], g_ptr_array_index (warnings, j)))
				matches++;
		g_assert_cmpuint (matches, ==, 1);
	}
	g_assert_false (info->valid);
	g_assert_null (info->forecast);
	g_assert_null (info->radar);
	weather_info_free (info);
}

/* Copies a fixture to the address the code asks for. */
static void
place (const char *folder, const char *fixture, const char *name)
{
	g_autofree char *source = g_test_build_filename (G_TEST_DIST, "data", "weather", fixture, NULL);
	g_autofree char *target = g_build_filename (folder, name, NULL);
	g_autofree char *parent = g_path_get_dirname (target);
	g_autofree char *contents = NULL;
	gsize length;

	g_assert_true (g_file_get_contents (source, &contents, &length, NULL));
	g_assert_cmpint (g_mkdir_with_parents (parent, 0700), ==, 0);
	g_assert_true (g_file_set_contents (target, contents, (gssize) length, NULL));
}

static void
set_address (const char *variable, const char *folder, const char *rest)
{
	g_autofree char *address = g_strconcat ("file://", folder, "/", rest, NULL);

	g_setenv (variable, address, TRUE);
}

typedef struct {
	const char *path;
	GTestFunc test;
	gboolean with_files;
} Case;

/* Runs a case with the addresses in a folder of its own, after the fixtures were put there. */
static void
run (gconstpointer data)
{
	const Case *c = data;
	g_autofree char *folder = g_build_filename (g_getenv ("TEST_FOLDER"), c->path, NULL);

	g_assert_cmpint (g_mkdir_with_parents (folder, 0700), ==, 0);
	set_address ("TEST_METAR_ADDRESS", folder, "metar/");
	set_address ("TEST_ZONE_ADDRESS", folder, "zone/");
	set_address ("TEST_METNO_ADDRESS", folder, "compact");
	set_address ("TEST_RADAR_ADDRESS", folder, "radar/");
	if (c->with_files) {
		place (folder, "metar/KPIT.TXT", "metar/" CODE ".TXT");
		place (folder, "zone/pa/paz021.txt", "zone/pa/paz021.txt");
		place (folder, "metno/compact.json", "compact" METNO_QUERY);
		place (folder, "radar/KPBZ_0.gif", "radar/KPBZ_0.gif");
	}

	c->test ();
}

int
main (int argc, char **argv)
{
	static const Case cases[] = {
		{ "/weather/report", test_report, TRUE },
		{ "/weather/zone", test_zone, TRUE },
		{ "/weather/metno", test_metno, TRUE },
		{ "/weather/radar", test_radar, TRUE },
		{ "/weather/missing", test_missing, FALSE },
	};
	gsize i;
	gint32 status;

	g_test_init (&argc, &argv, NULL);
	g_assert_nonnull (g_getenv ("TEST_FOLDER"));
	g_assert_true (gnome_vfs_init ());
	loop = g_main_loop_new (NULL, FALSE);

	for (i = 0; i < G_N_ELEMENTS (cases); i++)
		g_test_add_data_func (cases[i].path, &cases[i], run);
	status = g_test_run ();
	g_main_loop_unref (loop);
	gnome_vfs_shutdown ();
	return status;
}
