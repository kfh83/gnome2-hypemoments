#include <atk/atk.h>
#include "session.h"

static const char *stock_ids[] = {
	GNOME_STOCK_ATTACH, GNOME_STOCK_BOOK_OPEN, GNOME_STOCK_BOOK_RED, GNOME_STOCK_BOOK_GREEN, GNOME_STOCK_BOOK_BLUE,
	GNOME_STOCK_BOOK_YELLOW, GNOME_STOCK_TIMER, GNOME_STOCK_TIMER_STOP, GNOME_STOCK_TRASH, GNOME_STOCK_TRASH_FULL,
	GNOME_STOCK_MAIL_NEW, GNOME_STOCK_MAIL, GNOME_STOCK_MAIL_RCV, GNOME_STOCK_MAIL_SND, GNOME_STOCK_MAIL_RPL,
	GNOME_STOCK_MAIL_FWD, GNOME_STOCK_MIC, GNOME_STOCK_VOLUME, GNOME_STOCK_MIDI, GNOME_STOCK_LINE_IN,
	GNOME_STOCK_TABLE_BORDERS, GNOME_STOCK_TABLE_FILL, GNOME_STOCK_TEXT_BULLETED_LIST,
	GNOME_STOCK_TEXT_NUMBERED_LIST, GNOME_STOCK_TEXT_INDENT, GNOME_STOCK_TEXT_UNINDENT, GNOME_STOCK_ABOUT,
	GNOME_STOCK_BLANK, GNOME_STOCK_NOT, GNOME_STOCK_SCORES, GNOME_STOCK_MULTIPLE_FILE, GNOME_STOCK_AUTHENTICATION,
};

static void
test_stock (void)
{
	GtkWidget *widget = g_object_ref_sink (gtk_label_new (NULL));
	guint i;

	for (i = 0; i < G_N_ELEMENTS (stock_ids); i++) {
		GdkPixbuf *icon = gtk_widget_render_icon (widget, stock_ids[i], GTK_ICON_SIZE_DIALOG, NULL);

		g_assert_nonnull (gtk_icon_factory_lookup_default (stock_ids[i]));
		g_assert_nonnull (icon);
		g_assert_cmpint (gdk_pixbuf_get_width (icon), >, 0);
		g_object_unref (icon);
	}
	gtk_widget_destroy (widget);
	g_object_unref (widget);
}

/* The program loads GTK's accessibility module when it is told to. */
static void
test_accessibility (void)
{
	const char *enabled = g_getenv ("GNOME_ACCESSIBILITY");

	if (enabled != NULL && atoi (enabled))
		g_assert_cmpstr (atk_get_toolkit_name (), ==, "GAIL");
	else
		g_assert_cmpstr (atk_get_toolkit_name (), !=, "GAIL");
}

int
main (int argc, char **argv)
{
	GnomeProgram *program;

	/* Modules that the desktop can do without only give a warning here. */
	program = gnome_program_init ("test-start", "1", LIBGNOMEUI_MODULE, argc, argv,
				      LIBGNOMEUI_PARAM_CRASH_DIALOG, FALSE, NULL);
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/start/stock", test_stock);
	g_test_add_func ("/start/accessibility", test_accessibility);
	return end_session (program);
}
