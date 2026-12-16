#include <config.h>
#include <string.h>
#include <glib.h>
#include <libxml/parser.h>
#include "gst-xml.h"
#include "gst-report-line.h"

int
main (void)
{
	xmlDocPtr doc;
	xmlNodePtr root, child;
	gchar *val;
	gchar *attr;

	doc = gst_xml_doc_create ("network");
	g_assert (doc != NULL);

	root = gst_xml_doc_get_root (doc);
	g_assert (root != NULL);

	gst_xml_element_add_with_content (root, "hostname", "testbox");
	child = gst_xml_element_find_first (root, "hostname");
	g_assert (child != NULL);

	val = gst_xml_element_get_content (child);
	g_assert (val != NULL);
	g_assert_cmpstr (val, ==, "testbox");
	g_free (val);

	gst_xml_element_set_attribute (child, "state", "true");
	g_assert (gst_xml_element_get_bool_attr (child, "state") == TRUE);

	attr = gst_xml_element_get_attribute (child, "state");
	g_assert (attr != NULL);
	g_assert_cmpstr (attr, ==, "true");
	g_free (attr);

	gst_xml_element_set_boolean (root, "enabled", TRUE);
	g_assert (gst_xml_element_get_boolean (root, "enabled") == TRUE);

	gst_xml_doc_destroy (doc);
	xmlCleanupParser ();

	return 0;
}
