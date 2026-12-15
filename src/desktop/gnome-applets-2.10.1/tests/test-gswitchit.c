/* Keyboard configurations and groups of libgswitchit, on an X server of the test's own */

#include <config.h>

#include <string.h>
#include <gdk/gdkx.h>
#include <X11/XKBlib.h>

#include "libgswitchit/gswitchit_config.h"
#include "libgswitchit/gswitchit_config_private.h"
#include "libgswitchit/gswitchit_engine.h"

static void
clear (GSwitchItKbdConfig *config)
{
	GSwitchItKbdConfigModelSet (config, NULL);
	GSwitchItKbdConfigLayoutsReset (config);
	GSwitchItKbdConfigOptionsReset (config);
}

static void
test_merge (void)
{
	char parent[XKL_MAX_CI_NAME_LENGTH], child[XKL_MAX_CI_NAME_LENGTH], longer[XKL_MAX_CI_NAME_LENGTH + 1];
	const char *merged;
	char *split_parent, *split_child;

	/* The longest names that fit */
	memset (parent, 'p', sizeof parent - 1);
	parent[sizeof parent - 1] = '\0';
	memset (child, 'c', sizeof child - 1);
	child[sizeof child - 1] = '\0';
	merged = GSwitchItKbdConfigMergeItems (parent, child);
	g_assert_nonnull (merged);
	g_assert_cmpuint (strlen (merged), ==, 2 * XKL_MAX_CI_NAME_LENGTH - 1);
	g_assert_true (GSwitchItKbdConfigSplitItems (merged, &split_parent, &split_child));
	g_assert_cmpstr (split_parent, ==, parent);
	g_assert_cmpstr (split_child, ==, child);

	g_assert_cmpstr (GSwitchItKbdConfigMergeItems ("us", NULL), ==, "us");
	g_assert_true (GSwitchItKbdConfigSplitItems ("us", &split_parent, &split_child));
	g_assert_cmpstr (split_parent, ==, "us");
	g_assert_null (split_child);

	memset (longer, 'l', sizeof longer - 1);
	longer[sizeof longer - 1] = '\0';
	g_assert_null (GSwitchItKbdConfigMergeItems (longer, "c"));
	g_assert_null (GSwitchItKbdConfigMergeItems ("p", longer));
}

static void
test_activate (void)
{
	GSwitchItKbdConfig wanted = { 0 }, found = { 0 };
	GSwitchItConfig config = { 0 };
	GSList *names;

	GSwitchItKbdConfigModelSet (&wanted, "pc105");
	GSwitchItKbdConfigLayoutsAdd (&wanted, "us", NULL);
	GSwitchItKbdConfigLayoutsAdd (&wanted, "de", "neo");
	GSwitchItKbdConfigOptionsAdd (&wanted, "grp", "grp:alt_shift_toggle");
	g_assert_true (GSwitchItKbdConfigActivate (&wanted));

	GSwitchItKbdConfigLoadFromXCurrent (&found);
	g_assert_cmpstr (found.model, ==, "pc105");
	g_assert_true (GSwitchItKbdConfigEquals (&wanted, &found));
	g_assert_cmpuint (g_slist_length (found.layouts), ==, 2);
	g_assert_cmpstr (found.layouts->next->data, ==, "de\tneo");

	/* The groups are named after the layouts and their variants. */
	config.layoutNamesAsGroupNames = TRUE;
	names = GSwitchItConfigLoadGroupDescriptionsUtf8 (&config);
	g_assert_cmpuint (g_slist_length (names), ==, 2);
	g_assert_cmpstr (names->data, ==, "English (US)");
	g_assert_true (g_str_has_prefix (names->next->data, "German "));
	g_assert_nonnull (strstr (names->next->data, "Neo"));
	g_slist_free_full (names, g_free);

	clear (&wanted);
	clear (&found);
}

static GdkFilterReturn
forward (GdkXEvent *event, GdkEvent *unused, gpointer data)
{
	xkl_engine_filter_events (GSwitchItGetEngine (), event);
	return GDK_FILTER_CONTINUE;
}

/* Returns the group of the server once the engine has seen the events up to now. */
static gint32
server_group (void)
{
	XkbStateRec state;
	Display *display = GDK_DISPLAY_XDISPLAY (gdk_display_get_default ());

	XSync (display, False);
	while (gtk_events_pending ())
		gtk_main_iteration ();
	g_assert_cmpint (XkbGetState (display, XkbUseCoreKbd, &state), ==, Success);
	g_assert_cmpint (xkl_engine_get_current_state (GSwitchItGetEngine ())->group, ==, state.group);
	return state.group;
}

static void
test_groups (void)
{
	GSwitchItKbdConfig wanted = { 0 };
	GtkWidget *window = gtk_window_new (GTK_WINDOW_TOPLEVEL);

	/* The engine follows the group of the window with the focus. */
	gtk_widget_show (window);
	XSetInputFocus (GDK_DISPLAY_XDISPLAY (gdk_display_get_default ()), GDK_WINDOW_XID (window->window),
	                RevertToParent, CurrentTime);

	GSwitchItKbdConfigModelSet (&wanted, "pc105");
	GSwitchItKbdConfigLayoutsAdd (&wanted, "us", NULL);
	GSwitchItKbdConfigLayoutsAdd (&wanted, "fr", NULL);
	GSwitchItKbdConfigLayoutsAdd (&wanted, "de", NULL);
	g_assert_true (GSwitchItKbdConfigActivate (&wanted));
	gdk_window_add_filter (NULL, forward, NULL);
	gdk_window_add_filter (gdk_get_default_root_window (), forward, NULL);
	g_assert_cmpint (xkl_engine_start_listen (GSwitchItGetEngine (), XKLL_TRACK_KEYBOARD_STATE), ==, 0);
	xkl_engine_lock_group (GSwitchItGetEngine (), 0);
	g_assert_cmpint (server_group (), ==, 0);

	GSwitchItConfigLockNextGroup ();
	g_assert_cmpint (server_group (), ==, 1);
	GSwitchItConfigLockPrevGroup ();
	g_assert_cmpint (server_group (), ==, 0);
	/* The groups wrap around. */
	GSwitchItConfigLockPrevGroup ();
	g_assert_cmpint (server_group (), ==, 2);
	xkl_engine_stop_listen (GSwitchItGetEngine (), XKLL_TRACK_KEYBOARD_STATE);
	gtk_widget_destroy (window);
	clear (&wanted);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	gtk_init (&argc, &argv);
	g_assert_nonnull (GSwitchItGetEngine ());
	g_assert_nonnull (GSwitchItGetRegistry ());

	g_test_add_func ("/gswitchit/merge", test_merge);
	g_test_add_func ("/gswitchit/activate", test_activate);
	g_test_add_func ("/gswitchit/groups", test_groups);
	return g_test_run ();
}
