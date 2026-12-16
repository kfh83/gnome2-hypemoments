#include <config.h>
#include <glib.h>
#include "gsm-environment.h"

static void
check (const char *variable, const char *before, const char *after)
{
	if (before != NULL)
		g_setenv (variable, before, TRUE);
	else
		g_unsetenv (variable);
	gsm_environment_set_up ();
	g_assert_cmpstr (g_getenv (variable), ==, after);
}

static void
test_unset (void)
{
	check ("PATH", NULL, "/test/bin:/usr/local/bin:/usr/bin:/bin");
	check ("XDG_CONFIG_DIRS", NULL, "/test/etc/xdg:/etc/xdg");
	check ("XDG_DATA_DIRS", "", "/test/share:/usr/local/share:/usr/share");
	check ("GTK_PATH", NULL, "/test/lib/gtk-2.0");
}

static void
test_set (void)
{
	check ("XDG_DATA_DIRS", "/usr/share/desktop:/usr/share", "/test/share:/usr/share/desktop:/usr/share");
	check ("XDG_DATA_DIRS", "/test/share2:/test", "/test/share:/test/share2:/test");
	check ("GTK_PATH", "/own", "/test/lib/gtk-2.0:/own");
}

/* The folders stay in the order that the user gave. */
static void
test_listed (void)
{
	check ("XDG_DATA_DIRS", "/usr/share:/test/share", "/usr/share:/test/share");
	check ("XDG_DATA_DIRS", "/test/share//:/usr/share", "/test/share//:/usr/share");
}

static void
test_freetype (void)
{
	check ("FREETYPE_PROPERTIES", NULL, GSM_FREETYPE_PROPERTIES);
	check ("FREETYPE_PROPERTIES", "truetype:interpreter-version=40", GSM_FREETYPE_PROPERTIES);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/environment/unset", test_unset);
	g_test_add_func ("/environment/set", test_set);
	g_test_add_func ("/environment/listed", test_listed);
	g_test_add_func ("/environment/freetype", test_freetype);
	return g_test_run ();
}
