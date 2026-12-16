#include <config.h>
#include <glib.h>
#include <string.h>
#include "ephy-string.h"
#include "ephy-zoom.h"

int
main (void)
{
	gulong val = 0;
	char buf[] = "hello\tworld\n";
	float z;

	g_assert_true (ephy_string_to_int ("42", &val));
	g_assert_cmpuint (val, ==, 42);
	g_assert_false (ephy_string_to_int ("notanumber", &val));

	ephy_string_blank_chr (buf);
	g_assert_cmpstr (buf, ==, "hello world ");

	z = ephy_zoom_get_changed_zoom_level (1.0f, 1);
	g_assert (z > 1.0f);

	return 0;
}
