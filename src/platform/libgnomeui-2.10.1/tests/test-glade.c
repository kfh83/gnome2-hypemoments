#include <string.h>
#include <glade/glade.h>
#include "session.h"

static const char interface[] =
	"<glade-interface><requires lib=\"gnome\"/>"
	"<widget class=\"GnomeApp\" id=\"app\"><property name=\"title\">App</property>"
	"<child internal-child=\"dock\"><widget class=\"BonoboDock\" id=\"dock\">"
	"<child><widget class=\"GtkLabel\" id=\"contents\"/></child></widget></child>"
	"<child internal-child=\"appbar\"><widget class=\"GnomeAppBar\" id=\"bar\"/></child></widget>"
	"<widget class=\"GnomeAbout\" id=\"about\"><property name=\"name\">App</property>"
	"<property name=\"authors\">One\nTwo</property><property name=\"documenters\">Three</property></widget>"
	"</glade-interface>";

static void
test_interface (void)
{
	GladeXML *xml = glade_xml_new_from_buffer (interface, strlen (interface), NULL, NULL);
	GtkWidget *app, *about;
	g_autofree char *name = NULL;

	g_assert_nonnull (xml);
	app = glade_xml_get_widget (xml, "app");
	about = glade_xml_get_widget (xml, "about");
	g_assert_true (GNOME_APP (app)->contents == glade_xml_get_widget (xml, "contents"));
	g_assert_true (GNOME_APP (app)->statusbar == glade_xml_get_widget (xml, "bar"));
	g_object_get (about, "name", &name, NULL);
	g_assert_cmpstr (name, ==, "App");

	gtk_widget_destroy (app);
	gtk_widget_destroy (about);
	g_object_unref (xml);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("test-glade", argc, argv);

	glade_init ();
	g_test_add_func ("/glade/interface", test_interface);
	return end_session (program);
}
