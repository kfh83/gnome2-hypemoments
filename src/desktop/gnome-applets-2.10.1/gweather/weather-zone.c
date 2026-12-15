/* Forecasts for the forecast zones of the US National Weather Service */

#include <config.h>

#include <string.h>
#include <gnome.h>
#include "weather.h"

#ifndef ZONE_ADDRESS
#define ZONE_ADDRESS "https://tgftp.nws.noaa.gov/data/forecasts/zone/"
#endif

/* A zone is a state, the letter Z and a number, such as PAZ021. */
gboolean weather_zone_is_valid (const gchar *zone)
{
    return strlen (zone) == 6 && g_ascii_isupper (zone[0]) && g_ascii_isupper (zone[1]) && zone[2] == 'Z'
        && g_ascii_isdigit (zone[3]) && g_ascii_isdigit (zone[4]) && g_ascii_isdigit (zone[5]);
}

/**
 *  Human's don't deal well with .MONDAY...SUNNY AND BLAH BLAH.TUESDAY...THEN THIS AND THAT.WEDNESDAY...RAINY BLAH BLAH.
 *  This function makes it easier to read.
 */
static gchar* formatWeatherMsg (gchar* forecast)
{
    gchar* ptr = forecast;
    gchar* startLine = NULL;

    while (0 != *ptr) {
        if (ptr[0] == '\n' && ptr[1] == '.') {
            if (NULL == startLine) {
                /* Drops the header before the first period. */
                memmove(forecast, ptr, strlen(ptr) + 1);
                ptr = forecast;
                ptr[0] = ' ';
            }
            ptr[1] = '\n';
            ptr += 2;
            startLine = ptr;

        } else if (ptr[0] == '.' && ptr[1] == '.' && ptr[2] == '.' && NULL != startLine) {
            memmove(startLine + 2, startLine, (ptr - startLine) * sizeof(gchar));
            startLine[0] = ' ';
            startLine[1] = '\n';
            ptr[2] = '\n';

            ptr += 3;

        } else if (ptr[0] == '$' && ptr[1] == '$') {
            ptr[0] = ptr[1] = ' ';

        } else {
            ptr++;
        }
    }

    return forecast;
}


static void zone_forecast_received (const char *contents, gsize length, const char *reason, gpointer data)
{
    WeatherInfo *info = data;

    info->forecast_download = NULL;
    if (contents)
        info->forecast = formatWeatherMsg (g_strdup (contents));
    else
        g_warning (_("[!] Failed to get the forecast for %s: %s"), info->location->zone, reason);
    requests_done_check (info);
}

void zone_forecast_start (WeatherInfo *info)
{
    gchar *zone, *address;

    /* The address names the state and the zone in lower case. */
    zone = g_ascii_strdown (info->location->zone, -1);
    address = g_strdup_printf ("%s%.2s/%s.txt", ZONE_ADDRESS, zone, zone);
    info->forecast_download = download_start (address, zone_forecast_received, info);
    g_free (address);
    g_free (zone);
}
