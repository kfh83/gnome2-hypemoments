/* Tests for libkbdraw, libgswitchit, and libxkbfile-based XKB layout preview */

#include <config.h>

#include <string.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <X11/XKBlib.h>
#include <X11/extensions/XKBrules.h>

#include "libkbdraw/keyboard-drawing.h"
#include "libgswitchit/gswitchit_config.h"
#include "libgswitchit/gswitchit_config_private.h"
#include "libgswitchit/gswitchit_engine.h"

static void
test_kbdraw_render_and_rotation (void)
{
	GtkWidget *window;
	GtkWidget *widget;
	KeyboardDrawing *drawing;
	GdkPixbuf *pixbuf;
	GList *iter;
	guint prev_prio = 0;
	int key_count = 0;
	int i;

	static KeyboardDrawingGroupLevel gl[KEYBOARD_DRAWING_POS_TOTAL] = {
		{ 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 }
	};
	static KeyboardDrawingGroupLevel *glp[KEYBOARD_DRAWING_POS_TOTAL] = {
		&gl[0], &gl[1], &gl[2], &gl[3]
	};

	window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	widget = keyboard_drawing_new ();
	drawing = KEYBOARD_DRAWING (widget);
	keyboard_drawing_set_groups_levels (drawing, glp);
	gtk_widget_set_size_request (widget, 640, 240);
	gtk_container_add (GTK_CONTAINER (window), widget);
	gtk_widget_show_all (window);
	while (gtk_events_pending ())
		gtk_main_iteration ();

	/* Verify g_list_sort preserved all items and sorted them by priority. */
	g_assert_nonnull (drawing->keyboard_items);
	for (iter = drawing->keyboard_items; iter != NULL; iter = iter->next) {
		KeyboardDrawingItem *item = iter->data;
		g_assert_cmpuint (item->priority, >=, prev_prio);
		prev_prio = item->priority;
		if (item->type == KEYBOARD_DRAWING_ITEM_TYPE_KEY)
			key_count++;
	}
	/* A standard keyboard geometry has at least 50 keys; losing the list head drops most of them. */
	g_assert_cmpint (key_count, >=, 50);

	/* Give the first section a non-zero angle so draw_key() calls rotate_coordinate()
	 * and draw_layout() exercises pango_fc_font_map_set_default_substitute().
	 * Before the rotate_coordinate() fix, passing (gint *)&p.x wrote 4 bytes into
	 * 2-byte XkbPointRec.x, corrupting p.y and triggering ASan/UBSan. */
	g_assert_nonnull (drawing->xkb);
	g_assert_nonnull (drawing->xkb->geom);
	g_assert_cmpint (drawing->xkb->geom->num_sections, >, 0);
	for (i = 0; i < drawing->xkb->geom->num_sections; i++)
		drawing->xkb->geom->sections[i].angle = 150;
	for (iter = drawing->keyboard_items; iter != NULL; iter = iter->next) {
		KeyboardDrawingItem *item = iter->data;
		item->angle = 150;
	}

	/* Force a fresh draw into drawing->pixmap. */
	if (drawing->pixmap != NULL) {
		g_object_unref (drawing->pixmap);
		drawing->pixmap = NULL;
	}
	pixbuf = keyboard_drawing_get_pixbuf (drawing);
	g_assert_nonnull (pixbuf);
	g_assert_cmpint (gdk_pixbuf_get_width (pixbuf), >, 0);
	g_assert_cmpint (gdk_pixbuf_get_height (pixbuf), >, 0);
	g_object_unref (pixbuf);

	/* Reset angle to 0 and render again to exercise the angle == 0 reset path. */
	for (iter = drawing->keyboard_items; iter != NULL; iter = iter->next) {
		KeyboardDrawingItem *item = iter->data;
		item->angle = 0;
	}
	if (drawing->pixmap != NULL) {
		g_object_unref (drawing->pixmap);
		drawing->pixmap = NULL;
	}
	pixbuf = keyboard_drawing_get_pixbuf (drawing);
	g_assert_nonnull (pixbuf);
	g_object_unref (pixbuf);

	gtk_widget_destroy (window);
}

static void
test_xkb_components_and_gswitchit (void)
{
	GSwitchItKbdConfig wanted = { 0 };
	GSwitchItKbdConfig found = { 0 };
	XkbRF_VarDefsRec vdefs;
	XkbRF_RulesPtr rules = NULL;
	XkbComponentNamesRec comps;
	char *rules_file = NULL;
	Display *dpy = GDK_DISPLAY_XDISPLAY (gdk_display_get_default ());
	GtkWidget *window;
	GtkWidget *widget;

	/* Exercise libxklavier 5.4 via libgswitchit. */
	g_assert_nonnull (GSwitchItGetEngine ());
	g_assert_nonnull (GSwitchItGetRegistry ());
	GSwitchItKbdConfigModelSet (&wanted, "pc105");
	GSwitchItKbdConfigLayoutsAdd (&wanted, "us", NULL);
	GSwitchItKbdConfigLayoutsAdd (&wanted, "de", NULL);
	g_assert_true (GSwitchItKbdConfigActivate (&wanted));
	GSwitchItKbdConfigLoadFromXCurrent (&found);
	g_assert_cmpstr (found.model, ==, "pc105");
	g_assert_cmpuint (g_slist_length (found.layouts), ==, 2);

	/* Exercise libxkbfile component resolution used by gnome-keyboard-properties-xkbpv.c. */
	memset (&vdefs, 0, sizeof (vdefs));
	memset (&comps, 0, sizeof (comps));
	g_assert_true (XkbRF_GetNamesProp (dpy, &rules_file, &vdefs));
	g_assert_nonnull (rules_file);
	{
		g_autofree char *path = g_build_filename ("/usr/share/X11/xkb/rules", rules_file, NULL);
		rules = XkbRF_Load (path, NULL, True, True);
	}
	g_assert_nonnull (rules);
	g_assert_true (XkbRF_GetComponents (rules, &vdefs, &comps));
	g_assert_nonnull (comps.keycodes);
	g_assert_nonnull (comps.symbols);
	g_assert_nonnull (comps.geometry);

	window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	widget = keyboard_drawing_new ();
	gtk_container_add (GTK_CONTAINER (window), widget);
	gtk_widget_show_all (window);
	g_assert_true (keyboard_drawing_set_keyboard (KEYBOARD_DRAWING (widget), &comps));

	/* Raise the first doodad's priority above section priority and trigger
	 * init_keys_and_doodads() via XkbStateNotify (track_modifiers). g_list_sort()
	 * must move the lower-priority items ahead of doodads[0]; discarding its return
	 * value leaves doodads[0] (priority 200*65536) at the head and drops the rest. */
	{
		KeyboardDrawing *drawing = KEYBOARD_DRAWING (widget);
		KeyboardDrawingItem *head;
		int wait_i;

		g_assert_nonnull (drawing->xkb);
		g_assert_nonnull (drawing->xkb->geom);
		g_assert_cmpint (drawing->xkb->geom->num_doodads, >, 0);
		drawing->xkb->geom->doodads[0].any.priority = 200;
		keyboard_drawing_set_track_modifiers (drawing, TRUE);
		XkbLockModifiers (dpy, XkbUseCoreKbd, LockMask, LockMask);
		XSync (dpy, False);
		for (wait_i = 0; wait_i < 20; wait_i++) {
			while (gtk_events_pending ())
				gtk_main_iteration ();
			if (drawing->mods & LockMask)
				break;
			g_usleep (10000);
		}
		g_assert_true ((drawing->mods & LockMask) != 0);
		g_assert_nonnull (drawing->keyboard_items);
		head = drawing->keyboard_items->data;
		g_assert_cmpuint (head->priority, <, 200U * 256U * 256U);
		g_assert_cmpuint (g_list_length (drawing->keyboard_items), >=, 50);
		XkbLockModifiers (dpy, XkbUseCoreKbd, LockMask, 0);
		XSync (dpy, False);
	}
	gtk_widget_destroy (window);

	free (comps.keymap);
	free (comps.keycodes);
	free (comps.compat);
	free (comps.types);
	free (comps.symbols);
	free (comps.geometry);
	XkbRF_Free (rules, True);
	free (rules_file);
	free (vdefs.model);
	free (vdefs.layout);
	free (vdefs.variant);
	free (vdefs.options);

	GSwitchItKbdConfigModelSet (&wanted, NULL);
	GSwitchItKbdConfigLayoutsReset (&wanted);
	GSwitchItKbdConfigOptionsReset (&wanted);
	GSwitchItKbdConfigModelSet (&found, NULL);
	GSwitchItKbdConfigLayoutsReset (&found);
	GSwitchItKbdConfigOptionsReset (&found);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	gtk_init (&argc, &argv);

	g_test_add_func ("/kbdraw/render-and-rotation", test_kbdraw_render_and_rotation);
	g_test_add_func ("/kbdraw/xkb-components-and-gswitchit", test_xkb_components_and_gswitchit);
	return g_test_run ();
}
