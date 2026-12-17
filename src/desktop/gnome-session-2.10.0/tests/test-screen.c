/* The functions of libXrandr below take the place of the library's, so no display changes its size. */
#include <config.h>
#include <unistd.h>
#include <gconf/gconf-client.h>
#include <gtk/gtk.h>
#include <X11/extensions/Xrandr.h>
#include "gsm-xrandr.h"

static XRRScreenSize sizes[] = { { 1024, 768, 0, 0 }, { 800, 600, 0, 0 }, { 640, 480, 0, 0 } };
static short rates[] = { 60, 75 };
static int chosen_size, chosen_rate;
static int minor_version = 1;

Bool
XRRQueryExtension (Display *display, int *event_base, int *error_base)
{
	return True;
}

Status
XRRQueryVersion (Display *display, int *major, int *minor)
{
	*major = 1;
	*minor = minor_version;
	return 1;
}

XRRScreenConfiguration *
XRRGetScreenInfo (Display *display, Window window)
{
	return (XRRScreenConfiguration *) sizes;
}

void
XRRFreeScreenConfigInfo (XRRScreenConfiguration *config)
{
}

XRRScreenSize *
XRRConfigSizes (XRRScreenConfiguration *config, int *count)
{
	*count = G_N_ELEMENTS (sizes);
	return sizes;
}

short *
XRRConfigRates (XRRScreenConfiguration *config, int size, int *count)
{
	*count = G_N_ELEMENTS (rates);
	return rates;
}

SizeID
XRRConfigCurrentConfiguration (XRRScreenConfiguration *config, Rotation *rotation)
{
	*rotation = RR_Rotate_0;
	return 0;
}

short
XRRConfigCurrentRate (XRRScreenConfiguration *config)
{
	return 60;
}

Status
XRRSetScreenConfigAndRate (Display *display, XRRScreenConfiguration *config, Drawable window, int size, Rotation rotation,
                           short rate, Time time)
{
	chosen_size = size;
	chosen_rate = rate;
	return RRSetConfigSuccess;
}

static void
set_screen (const char *computer, const char *resolution, int rate)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *folder = g_strdup_printf ("/desktop/gnome/screen/%s/0/", computer);
	g_autofree char *resolution_key = g_strconcat (folder, "resolution", NULL);
	g_autofree char *rate_key = g_strconcat (folder, "rate", NULL);

	if (resolution != NULL)
		g_assert_true (gconf_client_set_string (client, resolution_key, resolution, NULL));
	else
		gconf_client_unset (client, resolution_key, NULL);
	if (rate != 0)
		g_assert_true (gconf_client_set_int (client, rate_key, rate, NULL));
	else
		gconf_client_unset (client, rate_key, NULL);
	g_object_unref (client);
}

static void
expect (int size, int rate)
{
	chosen_size = chosen_rate = -1;
	gsm_set_display_properties ();
	g_assert_cmpint (chosen_size, ==, size);
	g_assert_cmpint (chosen_rate, ==, rate);
}

static void
test_settings (void)
{
	char computer[256];

	g_assert_cmpint (gethostname (computer, sizeof computer), ==, 0);

	/* Nothing changes without a setting. */
	expect (-1, -1);

	set_screen ("default", "800x600", 75);
	expect (1, 75);

	/* The setting of this computer comes first. */
	set_screen (computer, "640x480", 60);
	expect (2, 60);

	/* A part that is missing comes from the general setting. */
	set_screen (computer, "640x480", 0);
	expect (2, 75);
}

/* From 1.2 on each monitor has its own mode, and setting one size for the whole screen would undo that. */
static void
test_monitors (void)
{
	set_screen ("default", "800x600", 75);
	minor_version = 6;
	expect (-1, -1);
	minor_version = 1;
}

int
main (int argc, char **argv)
{
	gtk_test_init (&argc, &argv, NULL);
	g_test_add_func ("/screen/settings", test_settings);
	g_test_add_func ("/screen/monitors", test_monitors);
	return g_test_run ();
}
