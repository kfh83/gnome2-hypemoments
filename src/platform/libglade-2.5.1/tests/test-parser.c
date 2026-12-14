/* Reading interface files into GladeInterface structures and writing them back. */
#include <string.h>
#include <glib/gstdio.h>
#include <glade/glade-parser.h>

#define INTERFACE(contents) "<?xml version=\"1.0\"?><glade-interface>" contents "</glade-interface>"

static GladeInterface *
parse(const char *text)
{
	GladeInterface *interface = glade_parser_parse_buffer(text, strlen(text), NULL);

	g_assert_nonnull(interface);
	return interface;
}

static const char *
get_property(GladeWidgetInfo *widget, const char *name)
{
	guint i;

	for (i = 0; i < widget->n_properties; i++)
		if (!strcmp(widget->properties[i].name, name))
			return widget->properties[i].value;
	return NULL;
}

/* Only properties meant for other programs are left out. */
static void
test_agent(void)
{
	GladeInterface *interface = parse(INTERFACE(
		"<widget class='GtkLabel' id='label'>"
		"<property name='label' agent='libglade'>ours</property>"
		"<property name='cxx_name' agent='glademm'>theirs</property>"
		"</widget>"));

	g_assert_cmpstr(get_property(interface->toplevels[0], "label"), ==, "ours");
	g_assert_null(get_property(interface->toplevels[0], "cxx_name"));
	glade_interface_destroy(interface);
}

/* A property's context doesn't carry over to the next property. */
static void
test_context(void)
{
	GladeInterface *interface = parse(INTERFACE(
		"<widget class='GtkWindow' id='window'>"
		"<property name='title' translatable='yes' context='yes'>Menu|Open</property>"
		"<property name='role' translatable='yes'>left|right</property>"
		"</widget>"));

	g_assert_cmpstr(get_property(interface->toplevels[0], "title"), ==, "Open");
	g_assert_cmpstr(get_property(interface->toplevels[0], "role"), ==, "left|right");
	glade_interface_destroy(interface);
}

static void
test_missing_attributes(void)
{
	GladeInterface *interface;

	g_test_expect_message("libglade", G_LOG_LEVEL_WARNING, "*missing required attributes*");
	interface = parse(INTERFACE("<widget/>"));
	g_test_assert_expected_messages();

	g_assert_cmpstr(interface->toplevels[0]->classname, ==, "");
	g_assert_cmpstr(interface->toplevels[0]->name, ==, "");
	glade_interface_destroy(interface);
}

/* A file that ends inside an element gives an error and no interface. */
static void
test_truncated(void)
{
	const char *text = "<?xml version=\"1.0\"?><glade-interface><widget class='GtkWindow' id='window'><child>";

	g_test_expect_message("XML", G_LOG_LEVEL_CRITICAL, "*");
	g_test_expect_message("libglade", G_LOG_LEVEL_WARNING, "*widget_depth*");
	g_test_expect_message("libglade", G_LOG_LEVEL_WARNING, "did not finish*");
	g_assert_null(glade_parser_parse_buffer(text, strlen(text), NULL));
	g_test_assert_expected_messages();
}

static void
test_dump(void)
{
	static const char text[] = INTERFACE(
		"<requires lib='gtk'/>"
		"<widget class='GtkWindow' id='window'>"
		"<property name='title'>Fish &amp; &lt;chips&gt;</property>"
		"<accessibility>"
		"<atkproperty name='accessible_name'>Main</atkproperty>"
		"<atkaction action_name='click' description='Press'/>"
		"<atkrelation target='box' type='labelled-by'/>"
		"</accessibility>"
		"<signal name='destroy' handler='on_destroy' object='box' after='yes'/>"
		"<accelerator key='F1' modifiers='GDK_SHIFT_MASK | GDK_CONTROL_MASK' signal='activate_focus'/>"
		"<child internal-child='vbox'>"
		"<widget class='GtkHBox' id='box'/>"
		"<packing><property name='expand'>True</property><property name='padding'>7</property></packing>"
		"</child>"
		"</widget>");
	GladeInterface *interface = parse(text);
	GladeWidgetInfo *window;
	GladeChildInfo *child;
	GError *error = NULL;
	char *path;
	int file = g_file_open_tmp("libglade-XXXXXX", &path, &error);

	g_assert_no_error(error);
	g_close(file, NULL);
	glade_interface_dump(interface, path);
	glade_interface_destroy(interface);
	interface = glade_parser_parse_file(path, NULL);
	g_unlink(path);
	g_free(path);

	g_assert_nonnull(interface);
	g_assert_cmpuint(interface->n_requires, ==, 1);
	g_assert_cmpstr(interface->requires[0], ==, "gtk");
	window = interface->toplevels[0];
	g_assert_cmpstr(get_property(window, "title"), ==, "Fish & <chips>");
	g_assert_cmpuint(window->n_atk_props, ==, 1);
	g_assert_cmpstr(window->atk_props[0].value, ==, "Main");
	g_assert_cmpuint(window->n_atk_actions, ==, 1);
	g_assert_cmpstr(window->atk_actions[0].description, ==, "Press");
	g_assert_cmpuint(window->n_relations, ==, 1);
	g_assert_cmpstr(window->relations[0].target, ==, "box");
	g_assert_cmpuint(window->n_signals, ==, 1);
	g_assert_cmpstr(window->signals[0].object, ==, "box");
	g_assert_true(window->signals[0].after);
	g_assert_cmpuint(window->n_accels, ==, 1);
	g_assert_cmpuint(window->accels[0].modifiers, ==, GDK_SHIFT_MASK | GDK_CONTROL_MASK);

	g_assert_cmpuint(window->n_children, ==, 1);
	child = &window->children[0];
	g_assert_cmpstr(child->internal_child, ==, "vbox");
	g_assert_cmpstr(child->child->name, ==, "box");
	g_assert_cmpuint(child->n_properties, ==, 2);
	g_assert_cmpstr(child->properties[0].name, ==, "expand");
	g_assert_cmpstr(child->properties[1].value, ==, "7");
	glade_interface_destroy(interface);
}

int
main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	g_test_add_func("/parser/agent", test_agent);
	g_test_add_func("/parser/context", test_context);
	g_test_add_func("/parser/missing-attributes", test_missing_attributes);
	g_test_add_func("/parser/truncated", test_truncated);
	g_test_add_func("/parser/dump", test_dump);
	return g_test_run();
}
