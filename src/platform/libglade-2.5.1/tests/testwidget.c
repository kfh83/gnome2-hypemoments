/* A module that adds one widget type to libglade. */
#include <gtk/gtk.h>
#include <glade/glade.h>
#include <glade/glade-build.h>

typedef GtkLabel TestWidget;
typedef GtkLabelClass TestWidgetClass;
GType test_widget_get_type(void);
G_DEFINE_TYPE(TestWidget, test_widget, GTK_TYPE_LABEL)

static void
test_widget_class_init(TestWidgetClass *class)
{
}

static void
test_widget_init(TestWidget *self)
{
}

GLADE_MODULE_CHECK_INIT

void
glade_module_register_widgets(void)
{
	glade_provide("testwidget");
	glade_register_widget(test_widget_get_type(), NULL, NULL, NULL);
}
