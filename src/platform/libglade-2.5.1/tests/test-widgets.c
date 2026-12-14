/* Building widgets from interface descriptions. */
#include <gtk/gtk.h>
#include <glade/glade.h>
#include <glade/glade-build.h>

#define INTERFACE(contents) "<?xml version=\"1.0\"?><glade-interface>" contents "</glade-interface>"

static GladeXML *
build(const char *text)
{
	GladeXML *xml = glade_xml_new_from_buffer(text, strlen(text), NULL, NULL);

	g_assert_nonnull(xml);
	return xml;
}

/* A button that loads its own contents from an interface, as composite widgets do. */
typedef GtkButton NestedButton;
typedef GtkButtonClass NestedButtonClass;
GType nested_button_get_type(void);
G_DEFINE_TYPE(NestedButton, nested_button, GTK_TYPE_BUTTON)

static void
nested_button_class_init(NestedButtonClass *class)
{
}

static void
nested_button_init(NestedButton *self)
{
	GladeXML *xml = build(INTERFACE(
		"<widget class='GtkLabel' id='inner'>"
		"<property name='label'>inner</property><property name='xpad'>3</property>"
		"<property name='ypad'>4</property><property name='selectable'>True</property>"
		"</widget>"));

	g_object_set_data_full(G_OBJECT(self), "inner", g_object_ref_sink(glade_xml_get_widget(xml, "inner")),
		g_object_unref);
	g_object_unref(xml);
}

static void
test_nested(void)
{
	GladeXML *xml;
	GtkWidget *button;

	g_type_ensure(nested_button_get_type());
	xml = build(INTERFACE(
		"<widget class='NestedButton' id='outer'>"
		"<property name='label'>outer</property><property name='border_width'>9</property>"
		"</widget>"));
	button = g_object_ref_sink(glade_xml_get_widget(xml, "outer"));
	g_assert_cmpstr(gtk_button_get_label(GTK_BUTTON(button)), ==, "outer");
	g_assert_cmpuint(gtk_container_get_border_width(GTK_CONTAINER(button)), ==, 9);
	g_assert_cmpstr(gtk_label_get_text(g_object_get_data(G_OBJECT(button), "inner")), ==, "inner");

	g_object_unref(xml);
	gtk_widget_destroy(button);
	g_object_unref(button);
}

static void
test_invisible_char(void)
{
	GladeXML *xml = build(INTERFACE(
		"<widget class='GtkEntry' id='entry'><property name='invisible_char'>\342\227\217</property></widget>"));
	GtkWidget *entry = g_object_ref_sink(glade_xml_get_widget(xml, "entry"));

	g_assert_cmphex(gtk_entry_get_invisible_char(GTK_ENTRY(entry)), ==, 0x25CF);
	g_object_unref(xml);
	g_object_unref(entry);
}

static void
assert_freed(GladeXML *xml, const char *name)
{
	GtkWidget *widget = g_object_ref_sink(glade_xml_get_widget(xml, name));
	gpointer pointer = widget;

	g_object_add_weak_pointer(G_OBJECT(widget), &pointer);
	g_object_unref(xml);
	gtk_widget_destroy(widget);
	g_object_unref(widget);
	g_assert_null(pointer);
}

static void
test_toolbar(void)
{
	GladeXML *xml = build(INTERFACE(
		"<widget class='GtkToolbar' id='toolbar'><child><widget class='button' id='button'>"
		"<property name='label'>gtk-open</property><property name='use_stock'>False</property>"
		"</widget></child></widget>"));
	GtkToolbar *toolbar = GTK_TOOLBAR(glade_xml_get_widget(xml, "toolbar"));
	GtkToolbarChild *child = toolbar->children->data;

	g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(child->label)), ==, "gtk-open");
	assert_freed(xml, "toolbar");
}

static void
test_combo_box_items(void)
{
	GladeXML *xml = build(INTERFACE(
		"<widget class='GtkComboBox' id='combo'><property name='items'>one\ntwo</property></widget>"));
	gpointer model = gtk_combo_box_get_model(GTK_COMBO_BOX(glade_xml_get_widget(xml, "combo")));

	g_assert_cmpint(gtk_tree_model_iter_n_children(model, NULL), ==, 2);
	g_object_add_weak_pointer(model, &model);
	assert_freed(xml, "combo");
	g_assert_null(model);
}

static void
test_column_widths(void)
{
	GladeXML *xml;
	GtkWidget *list;

	g_test_expect_message("libglade", G_LOG_LEVEL_WARNING, "*invalid column widths*");
	xml = build(INTERFACE(
		"<widget class='GtkCList' id='list'><property name='n_columns'>3</property>"
		"<property name='column_widths'>40,50,wide</property></widget>"));
	g_test_assert_expected_messages();
	list = glade_xml_get_widget(xml, "list");
	g_assert_cmpint(GTK_CLIST(list)->column[0].width, ==, 40);
	g_assert_cmpint(GTK_CLIST(list)->column[1].width, ==, 50);
	assert_freed(xml, "list");
}

/* Glade writes a page size for spin buttons too, and GTK doesn't accept one there. */
static void
test_spin_button(void)
{
	GladeXML *xml = build(INTERFACE(
		"<widget class='GtkSpinButton' id='spin'>"
		"<property name='adjustment'>5 1 100 2 10 10</property></widget>"));
	GtkSpinButton *spin = GTK_SPIN_BUTTON(glade_xml_get_widget(xml, "spin"));

	g_assert_cmpint(gtk_spin_button_get_value_as_int(spin), ==, 5);
	gtk_spin_button_set_value(spin, 100);
	g_assert_cmpint(gtk_spin_button_get_value_as_int(spin), ==, 100);
	assert_freed(xml, "spin");
}

static void
test_relative_file(void)
{
	GladeXML *xml = build(INTERFACE("<widget class='GtkLabel' id='label'/>"));
	char *path = glade_xml_relative_file(xml, "icons/a.png");

	g_assert_cmpstr(path, ==, "icons/a.png");
	g_free(path);
	assert_freed(xml, "label");
}

/* A relation with a widget that isn't in the interface doesn't outlive the GladeXML object. */
static void
test_missing_target(void)
{
	GladeXML *xml = build(INTERFACE(
		"<widget class='GtkLabel' id='label'><accessibility>"
		"<atkrelation target='nowhere' type='label-for'/></accessibility></widget>"));
	GtkWidget *label = glade_xml_get_widget(xml, "label");
	gpointer relations = atk_object_ref_relation_set(gtk_widget_get_accessible(label));

	g_object_add_weak_pointer(relations, &relations);
	g_object_unref(relations);
	assert_freed(xml, "label");
	g_assert_null(relations);
}

static void
on_clicked(GtkButton *button, gpointer data)
{
	(*(int *) data)++;
}

static void
test_signals(void)
{
	GladeXML *xml = build(INTERFACE(
		"<widget class='GtkButton' id='button'><signal name='clicked' handler='on_clicked'/></widget>"));
	int clicks = 0;

	glade_xml_signal_connect_data(xml, "on_clicked", G_CALLBACK(on_clicked), &clicks);
	gtk_button_clicked(GTK_BUTTON(glade_xml_get_widget(xml, "button")));
	g_assert_cmpint(clicks, ==, 1);
	assert_freed(xml, "button");
}

/* Loads the files given on the command line and the modules they require. */
static void
test_file(gconstpointer path)
{
	GladeXML *xml = glade_xml_new(path, NULL, NULL);

	g_assert_nonnull(xml);
	g_object_unref(xml);
}

int
main(int argc, char **argv)
{
	int i;

	gtk_test_init(&argc, &argv, NULL);
	g_test_add_func("/widgets/nested", test_nested);
	g_test_add_func("/widgets/invisible-char", test_invisible_char);
	g_test_add_func("/widgets/toolbar", test_toolbar);
	g_test_add_func("/widgets/combo-box-items", test_combo_box_items);
	g_test_add_func("/widgets/column-widths", test_column_widths);
	g_test_add_func("/widgets/spin-button", test_spin_button);
	g_test_add_func("/widgets/relative-file", test_relative_file);
	g_test_add_func("/widgets/missing-target", test_missing_target);
	g_test_add_func("/widgets/signals", test_signals);
	for (i = 1; i < argc; i++) {
		char *base = g_path_get_basename(argv[i]);
		char *name = g_strconcat("/widgets/file/", base, NULL);

		g_test_add_data_func(name, argv[i], test_file);
		g_free(name);
		g_free(base);
	}
	return g_test_run();
}
