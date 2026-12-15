/* Regression tests for NULL-value / NULL-icon guards in control-center, typing-break, and ui-properties */

#include <config.h>
#include <gtk/gtk.h>
#include <gconf/gconf-client.h>

#include "../control-center/control-center-categories.c"

int ui_properties_orig_main (int argc, char **argv);
#define main ui_properties_orig_main
#include "../capplets/ui-properties/gnome-ui-properties.c"
#undef main

static void
test_load_icon_null (void)
{
	/* Passing NULL icon previously crashed inside g_path_is_absolute(NULL). */
	GdkPixbuf *px = load_icon (NULL);
	if (px != NULL)
		g_object_unref (px);
}

static void
test_ui_properties_null_values (void)
{
	/* Unset GConf keys deliver NULL GConfValue to property editor callbacks. */
	toolbar_detachable_cb (NULL, NULL, NULL, NULL);
	toolbar_style_cb (NULL, NULL, NULL, NULL);
	menus_have_icons_cb (NULL, NULL, NULL, NULL);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	gtk_init (&argc, &argv);

	g_test_add_func ("/null-fixes/load-icon-null", test_load_icon_null);
	g_test_add_func ("/null-fixes/ui-properties-null-values", test_ui_properties_null_values);
	return g_test_run ();
}
