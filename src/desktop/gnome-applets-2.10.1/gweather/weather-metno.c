/* Forecasts for any place from MET Norway, the Norwegian Meteorological Institute */

#include <config.h>

#include <string.h>
#include <gnome.h>
#include "json-read.h"
#include "weather.h"

#ifndef METNO_ADDRESS
#define METNO_ADDRESS "https://api.met.no/weatherapi/locationforecast/2.0/compact"
#endif

/* The forecast reaches ten days ahead, so it touches eleven local days at most. */
#define MAX_DAYS 12

typedef struct {
	GDateTime *date;              /* local start of the first period of the day */
	gdouble low, high;            /* degrees Celsius */
	gboolean has_temperature;
	gdouble precipitation;        /* millimeters */
	const gchar *symbol;          /* weather of the period nearest to noon */
	gint32 symbol_distance;       /* hours between noon and the middle of that period */
} Day;

/* Names the weather of a symbol code of MET Norway, such as lightrainshowers_day, with the words of the METAR
 * reports where they exist.
 */
static const gchar *symbol_text (const gchar *symbol)
{
	static const struct {
		const gchar *name;
		WeatherSky sky;
	} skies[] = {
		{ "clearsky", SKY_CLEAR },
		{ "fair", SKY_FEW },
		{ "partlycloudy", SKY_SCATTERED },
		{ "cloudy", SKY_OVERCAST },
	};
	WeatherConditions cond = { TRUE, PHENOMENON_NONE, QUALIFIER_NONE };
	gchar *name, *rest;
	gboolean light, heavy, showers, thunder;
	gsize i, length;

	/* The part after the underscore names the time of day. */
	name = g_strndup (symbol, strcspn (symbol, "_"));

	for (i = 0; i < G_N_ELEMENTS (skies); i++) {
		if (strcmp (name, skies[i].name) == 0) {
			g_free (name);
			return weather_sky_string (skies[i].sky);
		}
	}

	rest = name;
	light = g_str_has_prefix (rest, "light");
	heavy = g_str_has_prefix (rest, "heavy");
	if (light || heavy)
		rest += 5;
	/* Some codes are spelled lightssleet and lightssnow. */
	if (light && (g_str_has_prefix (rest, "ssleet") || g_str_has_prefix (rest, "ssnow")))
		rest++;

	length = strlen (rest);
	thunder = g_str_has_suffix (rest, "andthunder");
	if (thunder)
		length -= strlen ("andthunder");
	showers = length >= strlen ("showers") && strncmp (rest + length - strlen ("showers"), "showers", strlen ("showers")) == 0;
	if (showers)
		length -= strlen ("showers");
	rest[length] = '\0';

	if (strcmp (rest, "rain") == 0)
		cond.phenomenon = PHENOMENON_RAIN;
	else if (strcmp (rest, "snow") == 0)
		cond.phenomenon = PHENOMENON_SNOW;
	else if (strcmp (rest, "fog") == 0)
		cond.phenomenon = PHENOMENON_FOG;
	else if (strcmp (rest, "sleet") == 0) {
		g_free (name);
		return _("[!] Sleet");
	}
	g_free (name);

	if (cond.phenomenon == PHENOMENON_NONE)
		return _("Unknown");

	if (thunder)
		cond.qualifier = QUALIFIER_THUNDERSTORM;
	else if (showers)
		cond.qualifier = QUALIFIER_SHOWERS;
	else if (light)
		cond.qualifier = QUALIFIER_LIGHT;
	else if (heavy)
		cond.qualifier = QUALIFIER_HEAVY;
	return weather_conditions_string (cond);
}

/* Adds one entry of the time series to the days. Returns FALSE when the days are full. */
static gboolean add_entry (JsonObject *entry, Day *days, gsize *count)
{
	JsonObject *data, *period;
	GDateTime *utc, *local;
	Day *day;
	const gchar *time, *symbol;
	gdouble value;

	time = json_read_string (entry, "time");
	utc = time ? g_date_time_new_from_iso8601 (time, NULL) : NULL;
	if (!utc)
		return TRUE;
	local = g_date_time_to_local (utc);

	day = *count ? &days[*count - 1] : NULL;
	if (!day || g_date_time_get_year (day->date) != g_date_time_get_year (local)
	    || g_date_time_get_day_of_year (day->date) != g_date_time_get_day_of_year (local)) {
		if (*count == MAX_DAYS) {
			g_date_time_unref (local);
			g_date_time_unref (utc);
			return FALSE;
		}
		day = &days[(*count)++];
		memset (day, 0, sizeof *day);
		day->date = g_date_time_ref (local);
	}

	data = json_read_object (entry, "data");
	if (json_read_number (json_read_object (json_read_object (data, "instant"), "details"), "air_temperature", &value)) {
		day->low = day->has_temperature ? MIN (day->low, value) : value;
		day->high = day->has_temperature ? MAX (day->high, value) : value;
		day->has_temperature = TRUE;
	}

	/* Six-hour periods start every hour at first, so only the ones that start at 0, 6, 12 and 18 o'clock UTC are
	 * counted, which don't overlap.
	 */
	period = json_read_object (data, "next_6_hours");
	if (period && g_date_time_get_hour (utc) % 6 == 0) {
		gint32 distance = ABS (g_date_time_get_hour (local) + 3 - 12);

		if (json_read_number (json_read_object (period, "details"), "precipitation_amount", &value))
			day->precipitation += value;
		symbol = json_read_string (json_read_object (period, "summary"), "symbol_code");
		if (symbol && (!day->symbol || distance < day->symbol_distance)) {
			day->symbol = symbol;
			day->symbol_distance = distance;
		}
	}

	g_date_time_unref (local);
	g_date_time_unref (utc);
	return TRUE;
}

/* Turns the answer of MET Norway into a forecast with one line for each day. Returns NULL when the answer has
 * another form.
 */
static gchar *metno_parse (const char *contents, gsize length, TempUnit unit)
{
	JsonParser *parser = json_parser_new ();
	JsonNode *root;
	JsonArray *series = NULL;
	Day days[MAX_DAYS];
	gsize count = 0, i;
	GString *text = NULL;

	if (json_parser_load_from_data (parser, contents, (gssize) length, NULL)) {
		root = json_parser_get_root (parser);
		if (root && JSON_NODE_HOLDS_OBJECT (root))
			series = json_read_array (json_read_object (json_node_get_object (root), "properties"), "timeseries");
	}

	if (series) {
		for (i = 0; i < json_array_get_length (series); i++)
			if (!add_entry (json_read_element (series, (guint) i), days, &count))
				break;

		text = g_string_new (_("[!] Forecast from MET Norway"));
		g_string_append_c (text, '\n');
	}

	for (i = 0; i < count; i++) {
		Day *day = &days[i];
		gchar *name, *low, *high;

		/* A day without a six-hour period is the end of the forecast or the rest of today. */
		if (day->symbol && day->has_temperature) {
			name = g_date_time_format (day->date, "%A");
			low = g_strdup (weather_temperature_string (TEMP_C_TO_F (day->low), unit, TRUE));
			high = g_strdup (weather_temperature_string (TEMP_C_TO_F (day->high), unit, TRUE));
			g_string_append_c (text, '\n');
			if (day->precipitation >= 0.05)
				/* Translators: the day, the weather, the lowest and highest temperatures and the
				 * millimeters of rain or snow
				 */
				g_string_append_printf (text, _("[!] %s: %s, %s to %s, %.1f mm"), name,
				                        symbol_text (day->symbol), low, high, day->precipitation);
			else
				/* Translators: the day, the weather and the lowest and highest temperatures */
				g_string_append_printf (text, _("[!] %s: %s, %s to %s"), name, symbol_text (day->symbol),
				                        low, high);
			g_free (high);
			g_free (low);
			g_free (name);
		}
		g_date_time_unref (day->date);
	}

	g_object_unref (parser);
	return text ? g_string_free (text, FALSE) : NULL;
}

static void metno_received (const char *contents, gsize length, const char *reason, gpointer data)
{
	WeatherInfo *info = data;

	info->forecast_download = NULL;
	if (contents) {
		info->forecast = metno_parse (contents, length, info->applet->gweather_pref.temperature_unit);
		if (!info->forecast)
			g_warning (_("[!] The forecast for %s has an unknown form"), info->location->name);
	} else {
		g_warning (_("[!] Failed to get the forecast for %s: %s"), info->location->name, reason);
	}
	requests_done_check (info);
}

void metno_forecast_start (WeatherInfo *info)
{
	gchar latitude[G_ASCII_DTOSTR_BUF_SIZE], longitude[G_ASCII_DTOSTR_BUF_SIZE];
	gchar *address;

	/* MET Norway asks for four decimals at most. */
	g_ascii_formatd (latitude, sizeof latitude, "%.4f", RADIANS_TO_DEGREES (info->location->latitude));
	g_ascii_formatd (longitude, sizeof longitude, "%.4f", RADIANS_TO_DEGREES (info->location->longitude));
	address = g_strdup_printf ("%s?lat=%s&lon=%s", METNO_ADDRESS, latitude, longitude);
	info->forecast_download = download_start (address, metno_received, info);
	g_free (address);
}
