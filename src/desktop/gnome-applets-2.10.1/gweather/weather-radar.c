/* Radar maps of the US National Weather Service, or from an address the user picked */

#include <config.h>

#include <gnome.h>
#include "weather.h"

#ifndef RADAR_ADDRESS
#define RADAR_ADDRESS "https://radar.weather.gov/ridge/standard/"
#endif

static void radar_received (const char *contents, gsize length, const char *reason, gpointer data)
{
    WeatherInfo *info = data;
    GdkPixbufLoader *loader;
    GError *error = NULL;

    info->radar_download = NULL;
    if (!contents) {
        g_warning (_("[!] Failed to get the radar map: %s"), reason);
        requests_done_check (info);
        return;
    }

    loader = gdk_pixbuf_loader_new ();
    if (gdk_pixbuf_loader_write (loader, (const guchar *) contents, length, &error)
        && gdk_pixbuf_loader_close (loader, &error)) {
        G_GNUC_BEGIN_IGNORE_DEPRECATIONS
        info->radar = g_object_ref (gdk_pixbuf_loader_get_animation (loader));
        G_GNUC_END_IGNORE_DEPRECATIONS
    } else {
        g_warning (_("[!] Failed to read the radar map: %s"), error->message);
        g_error_free (error);
        gdk_pixbuf_loader_close (loader, NULL);
    }
    g_object_unref (loader);
    requests_done_check (info);
}

void radar_start (WeatherInfo *info)
{
    gchar *address;

    if (info->radar_url)
        address = g_strdup (info->radar_url);
    else if (info->location->has_radar)
        address = g_strconcat (RADAR_ADDRESS, info->location->radar, "_0.gif", NULL);
    else
        return;

    info->radar_download = download_start (address, radar_received, info);
    g_free (address);
}
