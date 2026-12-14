#include <string.h>
#include <glade/glade.h>
#include <libbonoboui.h>

static const char interface[] =
	"<glade-interface><requires lib=\"bonobo\"/>"
	"<widget class=\"BonoboWindow\" id=\"window\"><child internal-child=\"vbox\">"
	"<widget class=\"GtkVBox\" id=\"box\">"
	"<child><widget class=\"BonoboDock\" id=\"dock\"><property name=\"allow_floating\">False</property>"
	"<child><widget class=\"BonoboDockItem\" id=\"item\"><property name=\"shadow_type\">GTK_SHADOW_IN</property>"
	"<child><widget class=\"GtkLabel\" id=\"label\"/></child></widget>"
	"<packing><property name=\"placement\">BONOBO_DOCK_LEFT</property><property name=\"band\">0</property>"
	"<property name=\"position\">0</property><property name=\"offset\">0</property></packing></child>"
	"<child><widget class=\"GtkEntry\" id=\"client\"/></child></widget></child>"
	"<child><widget class=\"BonoboWidget\" id=\"control\">"
	"<property name=\"moniker\">OAFIID:Bonobo_Sample_Entry</property>"
	/* The control doesn't have the first property, which gives a warning. */
	"<property name=\"nonsense\">1</property>"
	"<property name=\"text\">from glade</property></widget></child>"
	"</widget></child></widget></glade-interface>";

int
main (int argc, char **argv)
{
	GladeXML *xml;
	BonoboDock *dock;
	BonoboDockItem *item;
	BonoboDockPlacement placement;
	guint band, position, offset;
	char *text = NULL;

	g_assert_true (bonobo_ui_init ("test-glade", VERSION, &argc, argv));
	bonobo_activate ();
	glade_init ();

	xml = glade_xml_new_from_buffer (interface, strlen (interface), NULL, NULL);
	g_assert_nonnull (xml);
	g_assert_true (bonobo_window_get_contents (BONOBO_WINDOW (glade_xml_get_widget (xml, "window"))) ==
		       glade_xml_get_widget (xml, "box"));

	dock = BONOBO_DOCK (glade_xml_get_widget (xml, "dock"));
	item = bonobo_dock_get_item_by_name (dock, "item", &placement, &band, &position, &offset);
	g_assert_nonnull (item);
	g_assert_cmpint (placement, ==, BONOBO_DOCK_LEFT);
	g_assert_true (bonobo_dock_get_client_area (dock) == glade_xml_get_widget (xml, "client"));

	bonobo_widget_get_property (BONOBO_WIDGET (glade_xml_get_widget (xml, "control")),
				    "text", TC_CORBA_string, &text, NULL);
	g_assert_cmpstr (text, ==, "from glade");
	g_free (text);

	gtk_widget_destroy (glade_xml_get_widget (xml, "window"));
	g_object_unref (xml);

	return bonobo_ui_debug_shutdown ();
}
