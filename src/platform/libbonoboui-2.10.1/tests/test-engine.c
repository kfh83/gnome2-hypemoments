#include <string.h>
#include <libbonoboui.h>
#include <bonobo/bonobo-ui-engine-private.h>
#include <bonobo/bonobo-ui-node-private.h>
#include <bonobo/bonobo-ui-sync-menu.h>

static BonoboUIEngine *
engine_with_menu (GtkWidget **bar, const char *items)
{
	BonoboUIEngine *engine = bonobo_ui_engine_new (NULL);
	g_autofree char *xml = g_strdup_printf ("<Root><menu>%s</menu></Root>", items);

	*bar = g_object_ref_sink (gtk_menu_bar_new ());
	bonobo_ui_engine_add_sync (engine, bonobo_ui_sync_menu_new (engine, GTK_MENU_BAR (*bar), NULL, NULL));
	bonobo_ui_engine_xml_merge_tree (engine, "/", bonobo_ui_node_from_string (xml), "A");

	return engine;
}

static void
test_deregister_by_reference (void)
{
	BonoboUIEngine *engine = bonobo_ui_engine_new (NULL);
	BonoboUIComponent *known = bonobo_ui_component_new ("known");
	BonoboUIComponent *stranger = bonobo_ui_component_new ("stranger");

	bonobo_ui_engine_register_component (engine, "known", BONOBO_OBJREF (known));

	g_test_expect_message ("Bonobo", G_LOG_LEVEL_WARNING, "*non-registered*");
	bonobo_ui_engine_deregister_component_by_ref (engine, BONOBO_OBJREF (stranger));
	g_test_assert_expected_messages ();
	g_assert_true (bonobo_ui_engine_get_component (engine, "known") != CORBA_OBJECT_NIL);

	bonobo_ui_engine_deregister_component_by_ref (engine, BONOBO_OBJREF (known));
	g_assert_true (bonobo_ui_engine_get_component (engine, "known") == CORBA_OBJECT_NIL);

	bonobo_object_unref (BONOBO_OBJECT (known));
	bonobo_object_unref (BONOBO_OBJECT (stranger));
	g_object_unref (engine);
}

/* The engine lets go of a widget of the program when another one replaces it or the engine ends. */
static void
test_custom_widget (void)
{
	GtkWidget *bar, *first, *second;
	BonoboUIEngine *engine = engine_with_menu (&bar, "<submenu name=\"File\" label=\"F\"><control name=\"Custom\"/></submenu>");

	first = gtk_menu_item_new_with_label ("first");
	g_object_add_weak_pointer (G_OBJECT (first), (gpointer *) &first);
	bonobo_ui_engine_widget_set (engine, "/menu/File/Custom", first);
	g_assert_true (GTK_IS_MENU (first->parent));

	bonobo_ui_engine_widget_set (engine, "/menu/File/Custom", first);
	g_assert_true (GTK_IS_MENU (first->parent));

	second = gtk_menu_item_new_with_label ("second");
	g_object_add_weak_pointer (G_OBJECT (second), (gpointer *) &second);
	bonobo_ui_engine_widget_set (engine, "/menu/File/Custom", second);
	g_assert_null (first);
	g_assert_true (GTK_IS_MENU (second->parent));

	g_object_unref (engine);
	g_object_unref (bar);
	g_assert_null (second);
}

/* A wrong path must not leave the engine frozen. */
static void
test_custom_widget_wrong_path (void)
{
	GtkWidget *bar, *widget = g_object_ref_sink (gtk_menu_item_new ());
	BonoboUIEngine *engine = engine_with_menu (&bar, "");

	g_test_expect_message ("Bonobo", G_LOG_LEVEL_CRITICAL, "*node != NULL*");
	bonobo_ui_engine_widget_set (engine, "/menu/Nowhere", widget);
	g_test_assert_expected_messages ();
	g_assert_cmpint (engine->priv->frozen, ==, 0);

	g_object_unref (engine);
	g_object_unref (bar);
	g_object_unref (widget);
}

/* pos="top" in a menu that has no items yet. */
static void
test_insert_on_top (void)
{
	GtkWidget *bar;
	BonoboUIEngine *engine = engine_with_menu (&bar, "");
	const char *names[] = {"last", "first"};

	for (gsize i = 0; i < G_N_ELEMENTS (names); i++) {
		g_autofree char *xml = g_strdup_printf ("<menuitem name=\"%s\" label=\"x\" pos=\"top\"/>", names[i]);

		bonobo_ui_engine_xml_merge_tree (engine, "/menu", bonobo_ui_node_from_string (xml), "A");
	}
	BonoboUINode *node = bonobo_ui_node_children (bonobo_ui_engine_get_path (engine, "/menu"));
	g_assert_cmpstr (bonobo_ui_node_peek_attr (node, "name"), ==, "first");
	g_assert_cmpstr (bonobo_ui_node_peek_attr (bonobo_ui_node_next (node), "name"), ==, "last");

	g_object_unref (engine);
	g_object_unref (bar);
}

/* The menu of a program can outlive the engine that filled it. */
static void
test_popup_outlives_engine (void)
{
	GtkWidget *bar, *menu = g_object_ref_sink (gtk_menu_new ());
	BonoboUIEngine *engine = engine_with_menu (&bar, "");
	BonoboUINode *popups = bonobo_ui_node_from_string ("<popups><popup name=\"P\"><menuitem name=\"a\" label=\"a\"/></popup></popups>");
	GList *children;

	bonobo_ui_engine_xml_merge_tree (engine, "/", popups, "A");
	bonobo_ui_sync_menu_add_popup (BONOBO_UI_SYNC_MENU (engine->priv->syncs->data), GTK_MENU (menu), "/popups/P");
	children = gtk_container_get_children (GTK_CONTAINER (menu));
	g_assert_cmpuint (g_list_length (children), ==, 1);
	g_list_free (children);

	g_object_unref (engine);
	gtk_widget_destroy (menu);
	g_object_unref (menu);
	g_object_unref (bar);
}

int
main (int argc, char **argv)
{
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_true (bonobo_ui_init ("test-engine", VERSION, &argc, argv));
	bonobo_activate ();

	g_test_add_func ("/engine/deregister-by-reference", test_deregister_by_reference);
	g_test_add_func ("/engine/custom-widget", test_custom_widget);
	g_test_add_func ("/engine/custom-widget-wrong-path", test_custom_widget_wrong_path);
	g_test_add_func ("/engine/insert-on-top", test_insert_on_top);
	g_test_add_func ("/engine/popup-outlives-engine", test_popup_outlives_engine);
	status = g_test_run ();

	return bonobo_ui_debug_shutdown () ? 1 : status;
}
