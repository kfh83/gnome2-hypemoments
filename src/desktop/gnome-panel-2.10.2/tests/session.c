#include <config.h>
#include <stdlib.h>
#include <string.h>
#include <gconf/gconf-client.h>
#include <gdk/gdkx.h>
#include <libbonoboui.h>
#include <libgnomeui/libgnomeui.h>
#include "session.h"
#include "panel-action-protocol.h"
#include "panel-config-global.h"
#include "panel-gconf.h"
#include "panel-globals.h"
#include "panel-lockdown.h"
#include "panel-multiscreen.h"
#include "panel-profile.h"
#include "panel-stock-icons.h"

/* The program that owns the panel's code defines these. */
GSList *panels, *panel_list;
GtkTooltips *panel_tooltips;

static const char *allowed_warning;

static void
handle_message (const char *domain, GLogLevelFlags level, const char *text, gpointer data)
{
	g_printerr ("%s: %s\n", domain ? domain : "panel", text);
	if ((level & (G_LOG_LEVEL_CRITICAL | G_LOG_LEVEL_WARNING)) && !(allowed_warning && strstr (text, allowed_warning)))
		abort ();
}

/* Fills the private GConf database. */
static void
load_settings (void)
{
	g_auto (GStrv) schemas = g_strsplit (g_getenv ("TEST_SCHEMAS"), ":", -1);
	const char *tool = g_getenv ("TEST_GCONFTOOL");

	for (gsize i = 0; schemas[i]; i++) {
		g_autofree char *option = g_strconcat ("--install-schema-file=", schemas[i], NULL);
		const char *command[] = { tool, option, NULL };
		int status;

		g_assert_true (g_spawn_sync (NULL, (char **) command, NULL, G_SPAWN_STDOUT_TO_DEV_NULL, NULL, NULL, NULL, NULL,
		                             &status, NULL));
		g_assert_cmpint (status, ==, 0);
	}

	const char *command[] = { tool, "--load", g_getenv ("TEST_ENTRIES"), NULL };
	int status;

	g_assert_true (g_spawn_sync (NULL, (char **) command, NULL, 0, NULL, NULL, NULL, NULL, &status, NULL));
	g_assert_cmpint (status, ==, 0);
}

void
session_start (int *argc, char ***argv, const char *expected_warning)
{
	g_test_init (argc, argv, NULL);
	allowed_warning = expected_warning;
	g_log_set_always_fatal (G_LOG_LEVEL_ERROR);
	g_log_set_default_handler (handle_message, NULL);
	load_settings ();

	gnome_program_init ("test-panel", "1", LIBGNOMEUI_MODULE, *argc, *argv, LIBGNOMEUI_PARAM_CRASH_DIALOG, FALSE,
	                    GNOME_PARAM_APP_DATADIR, "/usr/share", NULL);

	/* as the panel's main() does */
	panel_tooltips = gtk_tooltips_new ();
	panel_action_protocol_init ();
	panel_multiscreen_init ();
	panel_init_stock_icons_and_items ();
	gconf_client_add_dir (panel_gconf_get_client (), "/desktop/gnome/interface", GCONF_CLIENT_PRELOAD_NONE, NULL);
	panel_global_config_load ();
	panel_lockdown_init ();
	panel_profile_load ();
}

int
session_run (void)
{
	int result = g_test_run ();

	panel_lockdown_finalize ();
	return result;
}

PanelToplevel *
session_get_panel (void)
{
	PanelToplevel *panel = panel_profile_get_toplevel_by_id ("edge");

	g_assert_nonnull (panel);
	return panel;
}

static gboolean
set_flag (gpointer flag)
{
	*(gboolean *) flag = TRUE;
	return G_SOURCE_REMOVE;
}

void
session_wait (gboolean (*is_done) (gconstpointer data), gconstpointer data)
{
	gboolean too_late = FALSE;
	guint timeout = g_timeout_add_seconds (30, set_flag, &too_late);

	while (!is_done (data)) {
		g_main_context_iteration (NULL, TRUE);
		g_assert_false (too_late);
	}
	g_source_remove (timeout);
}

typedef struct {
	GType type;
	const char *text;
	GtkWidget *found;
} Search;

static void
search (GtkWidget *widget, gpointer data)
{
	Search *wanted = data;

	if (wanted->found)
		return;
	if (g_type_is_a (G_OBJECT_TYPE (widget), wanted->type)) {
		GtkWidget *label = GTK_IS_LABEL (widget) ? widget : NULL;

		if (wanted->text && !label && GTK_IS_CONTAINER (widget))
			label = session_find_widget (widget, GTK_TYPE_LABEL, NULL);
		if (!wanted->text || (label && strstr (gtk_label_get_text (GTK_LABEL (label)), wanted->text))) {
			wanted->found = widget;
			return;
		}
	}
	if (GTK_IS_CONTAINER (widget))
		gtk_container_forall (GTK_CONTAINER (widget), search, data);
}

GtkWidget *
session_find_widget (GtkWidget *container, GType type, const char *text)
{
	Search wanted = { .type = type, .text = text };

	gtk_container_forall (GTK_CONTAINER (container), search, &wanted);
	return wanted.found;
}

GtkWidget *
session_find_window (const char *text)
{
	GList *windows = gtk_window_list_toplevels ();
	GtkWidget *found = NULL;

	for (GList *l = windows; l && !found; l = l->next) {
		const char *title = gtk_window_get_title (l->data);

		if ((title && strstr (title, text)) || session_find_widget (l->data, GTK_TYPE_LABEL, text))
			found = l->data;
	}
	g_list_free (windows);
	return found;
}

void
session_drop (GtkWidget *widget, const char *target, const char *data)
{
	GtkSelectionData selection = { .data = (guchar *) data, .length = strlen (data), .format = 8 };
	GdkDragContext *context = gdk_drag_context_new ();

	context->protocol = GDK_DRAG_PROTO_NONE;
	context->actions = GDK_ACTION_COPY;
	context->targets = g_list_append (NULL, GDK_ATOM_TO_POINTER (gdk_atom_intern (target, FALSE)));
	g_signal_emit_by_name (widget, "drag_data_received", context, 0, 0, &selection, 0, GDK_CURRENT_TIME);
	g_object_unref (context);
}
