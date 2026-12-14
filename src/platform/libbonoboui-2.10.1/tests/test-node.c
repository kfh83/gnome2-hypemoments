#include <string.h>
#include <libbonoboui.h>
#include <bonobo/bonobo-ui-node-private.h>
#include <bonobo/bonobo-ui-private.h>
#include <bonobo/bonobo-ui-xml.h>

/* A copied child has to know its parent, or it can't be unlinked or named by its path. */
static void
test_copy (void)
{
	BonoboUINode *node = bonobo_ui_node_from_string ("<menu><submenu name=\"File\"><menuitem name=\"Open\"/></submenu></menu>");
	BonoboUINode *copy = bonobo_ui_node_copy (node, TRUE);
	BonoboUINode *submenu = bonobo_ui_node_children (copy);
	g_autofree char *path = bonobo_ui_xml_make_path (bonobo_ui_node_children (submenu));

	g_assert_true (bonobo_ui_node_parent (submenu) == copy);
	g_assert_cmpstr (path, ==, "/File/Open");

	bonobo_ui_node_free (node);
	bonobo_ui_node_free (copy);
}

/* A node that only has a name is transparent, also after it lost another attribute. */
static void
test_transparent (void)
{
	BonoboUINode *node = bonobo_ui_node_from_string ("<submenu name=\"File\" hidden=\"1\"/>");

	g_assert_false (bonobo_ui_node_transparent (node));
	bonobo_ui_node_remove_attr (node, "hidden");
	g_assert_true (bonobo_ui_node_transparent (node));

	bonobo_ui_node_free (node);
}

static void
test_content (void)
{
	BonoboUINode *node = bonobo_ui_node_from_string ("<item name=\"main\">a &lt; b</item>");
	char *content = bonobo_ui_node_get_content (node);
	char *text = bonobo_ui_node_to_string (node, TRUE);

	g_assert_cmpstr (content, ==, "a < b");
	g_assert_nonnull (strstr (text, ">a &lt; b</item>"));

	bonobo_ui_node_free_string (content);
	bonobo_ui_node_free_string (text);
	bonobo_ui_node_free (node);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	/* The class knows the attributes a path is made of. */
	g_type_class_unref (g_type_class_ref (BONOBO_TYPE_UI_XML));
	g_test_add_func ("/node/copy", test_copy);
	g_test_add_func ("/node/transparent", test_transparent);
	g_test_add_func ("/node/content", test_content);

	return g_test_run ();
}
