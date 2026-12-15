#include <config.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <libsoup/soup.h>
#include "evolution-webcal-notify.h"

int
main (int argc, char **argv)
{
	SoupUri *uri;

	gtk_init (&argc, &argv);

	uri = soup_uri_new ("http://example.invalid/calendar.ics");
	g_assert_nonnull (uri);
	g_assert_cmpstr (uri->host, ==, "example.invalid");
	soup_uri_free (uri);

	return 0;
}
