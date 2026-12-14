#include <string.h>
#include <libbonoboui.h>
#include <bonobo/bonobo-ui-private.h>

static const char ui[] =
	"<Root>"
	"<commands><cmd name=\"Save\" label=\"_Save\" accel=\"*Control*s\"/><cmd name=\"Bold\" state=\"1\"/></commands>"
	"<menu><submenu name=\"File\" label=\"_File\"><menuitem name=\"Save\" verb=\"\"/>"
	"<menuitem name=\"Bold\" id=\"Bold\" type=\"toggle\" label=\"Bold\"/></submenu></menu>"
	"<dockitem name=\"Top\" hlook=\"text\" vlook=\"icon\"><toolitem name=\"Save\" verb=\"Save\"/><toolitem name=\"B\" id=\"Bold\" type=\"toggle\" label=\"B\"/></dockitem>"
	"<dockitem name=\"Side\" placement=\"left\" hlook=\"text\" vlook=\"icon\"><toolitem name=\"Save2\" verb=\"Save\"/></dockitem>"
	"<status><item name=\"main\">Ready</item></status>"
	"</Root>";

typedef struct {
	GtkWidget         *window;
	BonoboUIEngine    *engine;
	BonoboUIComponent *component;
	guint              saved;
	char              *bold;
} Fixture;

static void
save_cb (BonoboUIComponent *component, gpointer data, const char *name)
{
	((Fixture *) data)->saved++;
}

static void
bold_cb (BonoboUIComponent *component, const char *path, Bonobo_UIComponent_EventType type, const char *state, gpointer data)
{
	Fixture *fixture = data;

	g_free (fixture->bold);
	fixture->bold = g_strdup (state);
}

static void
set_up (Fixture *fixture, gconstpointer data)
{
	fixture->window = bonobo_window_new ("test", "Test");
	fixture->engine = bonobo_window_get_ui_engine (BONOBO_WINDOW (fixture->window));
	fixture->component = bonobo_ui_component_new ("test");
	bonobo_ui_component_set_container (
		fixture->component,
		BONOBO_OBJREF (bonobo_window_get_ui_container (BONOBO_WINDOW (fixture->window))), NULL);
	bonobo_ui_component_add_verb (fixture->component, "Save", save_cb, fixture);
	bonobo_ui_component_add_listener (fixture->component, "Bold", bold_cb, fixture);
	bonobo_ui_component_set (fixture->component, "/", ui, NULL);
	gtk_widget_show (fixture->window);
	while (gtk_events_pending ())
		gtk_main_iteration ();
}

static void
tear_down (Fixture *fixture, gconstpointer data)
{
	bonobo_object_unref (BONOBO_OBJECT (fixture->component));
	gtk_widget_destroy (fixture->window);
	g_free (fixture->bold);
}

static GtkWidget *
widget_at (Fixture *fixture, const char *path)
{
	BonoboUINode *node = bonobo_ui_engine_get_path (fixture->engine, path);

	g_assert_nonnull (node);
	return bonobo_ui_engine_node_get_widget (fixture->engine, node);
}

static void
test_verbs (Fixture *fixture, gconstpointer data)
{
	GtkWidget *item = widget_at (fixture, "/menu/File/Save");

	g_assert_cmpstr (gtk_label_get_text (GTK_LABEL (GTK_BIN (item)->child)), ==, "Save");
	gtk_menu_item_activate (GTK_MENU_ITEM (item));
	g_assert_cmpuint (fixture->saved, ==, 1);

	g_signal_emit_by_name (widget_at (fixture, "/Top/Save"), "clicked");
	g_assert_cmpuint (fixture->saved, ==, 2);
}

/* The menu item and the toolbar button that share an id show the same state. */
static void
test_toggle (Fixture *fixture, gconstpointer data)
{
	GtkWidget *item = widget_at (fixture, "/menu/File/Bold");
	GtkWidget *button = widget_at (fixture, "/Top/B");

	g_assert_true (gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (item)));
	g_assert_true (gtk_toggle_tool_button_get_active (GTK_TOGGLE_TOOL_BUTTON (button)));

	gtk_toggle_tool_button_set_active (GTK_TOGGLE_TOOL_BUTTON (button), FALSE);
	g_assert_false (gtk_check_menu_item_get_active (GTK_CHECK_MENU_ITEM (item)));
	g_assert_cmpstr (fixture->bold, ==, "0");
}

static void
test_toolbar_look (Fixture *fixture, gconstpointer data)
{
	GtkToolbar *top = GTK_TOOLBAR (widget_at (fixture, "/Top"));
	GtkToolbar *side = GTK_TOOLBAR (widget_at (fixture, "/Side"));

	g_assert_cmpint (gtk_toolbar_get_orientation (top), ==, GTK_ORIENTATION_HORIZONTAL);
	g_assert_cmpint (gtk_toolbar_get_style (top), ==, GTK_TOOLBAR_TEXT);
	g_assert_cmpint (gtk_toolbar_get_orientation (side), ==, GTK_ORIENTATION_VERTICAL);

	/* The toolbar learns its direction after the first update. */
	bonobo_ui_engine_dirty_tree (fixture->engine, bonobo_ui_engine_get_path (fixture->engine, "/Side"));
	g_assert_cmpint (gtk_toolbar_get_style (side), ==, GTK_TOOLBAR_ICONS);
}

static GtkWidget *popup;

static gboolean
remember_popup (GSignalInvocationHint *hint, guint n_values, const GValue *values, gpointer data)
{
	GtkWidget *widget = g_value_get_object (&values[0]);

	if (GTK_IS_MENU (widget) && !gtk_menu_get_attach_widget (GTK_MENU (widget)))
		popup = widget;
	return TRUE;
}

/* The menu of the right mouse button marks the look the toolbar has, changes it, and goes away. */
static void
test_look_menu (Fixture *fixture, gconstpointer data)
{
	GtkToolbar *top;
	guint show_signal = g_signal_lookup ("show", GTK_TYPE_WIDGET);
	gulong hook = g_signal_add_emission_hook (show_signal, 0, remember_popup, NULL, NULL);
	GdkEvent *event = gdk_event_new (GDK_BUTTON_PRESS);
	GList *items, *looks;
	GtkWidget *submenu;
	gboolean handled;

	bonobo_ui_engine_config_set_path (fixture->engine, "/apps/test-window/UIConf/kvps");
	bonobo_ui_engine_xml_rm (fixture->engine, "/Top", "test");
	bonobo_ui_component_set (fixture->component, "/", ui, NULL);
	top = GTK_TOOLBAR (widget_at (fixture, "/Top"));

	event->button.window = g_object_ref (GTK_WIDGET (top)->window);
	event->button.button = 3;
	g_signal_emit_by_name (top, "button_press_event", event, &handled);
	gdk_event_free (event);
	g_signal_remove_emission_hook (show_signal, hook);
	g_assert_true (handled);
	g_assert_nonnull (popup);
	g_object_add_weak_pointer (G_OBJECT (popup), (gpointer *) &popup);

	items = gtk_container_get_children (GTK_CONTAINER (popup));
	submenu = gtk_menu_item_get_submenu (GTK_MENU_ITEM (items->data));
	gtk_menu_shell_select_item (GTK_MENU_SHELL (popup), items->data);
	while (!GTK_WIDGET_MAPPED (submenu))
		gtk_main_iteration ();
	looks = gtk_container_get_children (GTK_CONTAINER (submenu));
	g_assert_cmpuint (g_list_length (looks), ==, 3);
	g_assert_false (gtk_check_menu_item_get_active (g_list_nth_data (looks, 0)));
	g_assert_false (gtk_check_menu_item_get_active (g_list_nth_data (looks, 1)));
	g_assert_true (gtk_check_menu_item_get_active (g_list_nth_data (looks, 2)));

	gtk_menu_shell_activate_item (GTK_MENU_SHELL (submenu), looks->data, TRUE);
	g_list_free (looks);
	g_list_free (items);
	while (gtk_events_pending ())
		gtk_main_iteration ();

	g_assert_cmpint (gtk_toolbar_get_style (top), ==, GTK_TOOLBAR_BOTH);
	g_assert_null (popup);
}

int
main (int argc, char **argv)
{
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_true (bonobo_ui_init ("test-window", VERSION, &argc, argv));
	bonobo_activate ();

	g_test_add ("/window/verbs", Fixture, NULL, set_up, test_verbs, tear_down);
	g_test_add ("/window/toggle", Fixture, NULL, set_up, test_toggle, tear_down);
	g_test_add ("/window/toolbar-look", Fixture, NULL, set_up, test_toolbar_look, tear_down);
	g_test_add ("/window/look-menu", Fixture, NULL, set_up, test_look_menu, tear_down);
	status = g_test_run ();

	return bonobo_ui_debug_shutdown () ? 1 : status;
}
