#include <config.h>
#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <glib.h>
#include <glib/gstdio.h>
#include <gdk/gdkkeysyms.h>
#include <gtk/gtk.h>
#include <atk/atk.h>
#include <libxml/parser.h>
#include <libxml/tree.h>

#include <gal/util/e-bit-array.h>
#include <gal/util/e-cache.h>
#include <gal/util/e-iconv.h>
#include <gal/util/e-sorter-array.h>
#include <gal/util/e-text-event-processor-emacs-like.h>
#include <gal/util/e-util.h>
#include <gal/util/e-xml-utils.h>

#include <gal/widgets/color-group.h>
#include <gal/widgets/color-palette.h>
#include <gal/widgets/e-categories-master-list-array.h>
#include <gal/widgets/e-categories.h>
#include <gal/widgets/e-cursors.h>
#include <gal/widgets/e-file-selection.h>
#include <gal/widgets/e-gui-utils.h>
#include <gal/widgets/e-popup-menu.h>
#include <gal/widgets/e-unicode.h>
#include <gal/widgets/gal-combo-box.h>
#include <gal/widgets/gal-combo-stack.h>

#include <gal/e-table/e-cell-date.h>
#include <gal/e-table/e-cell-pixbuf.h>
#include <gal/e-table/e-cell-progress.h>
#include <gal/e-table/e-cell-text.h>
#include <gal/e-table/e-table-config.h>
#include <gal/e-table/e-table-extras.h>
#include <gal/e-table/e-table-field-chooser.h>
#include <gal/e-table/e-table-header.h>
#include <gal/e-table/e-table-memory-store.h>
#include <gal/e-table/e-table-scrolled.h>
#include <gal/e-table/e-table-simple.h>
#include <gal/e-table/e-table-sort-info.h>
#include <gal/e-table/e-table-specification.h>
#include <gal/e-table/e-table-state.h>
#include <gal/e-table/e-table-utils.h>
#include <gal/e-table/e-table-without.h>
#include <gal/e-table/e-table.h>
#include <gal/e-table/e-tree-memory-callbacks.h>
#include <gal/e-table/e-tree-memory.h>
#include <gal/e-table/e-tree-scrolled.h>
#include <gal/e-table/e-tree-sorted.h>
#include <gal/e-table/e-tree.h>

#include <gal/e-text/e-completion-view.h>
#include <gal/e-text/e-completion.h>
#include <gal/e-text/e-entry.h>
#include <gal/e-text/e-text.h>

#include <gal/menus/gal-define-views-dialog.h>
#include <gal/menus/gal-view-collection.h>
#include <gal/menus/gal-view-etable.h>
#include <gal/menus/gal-view-factory-etable.h>
#include <gal/menus/gal-view-instance-save-as-dialog.h>
#include <gal/menus/gal-view-instance.h>
#include <gal/menus/gal-view-new-dialog.h>

#include <gal/shortcut-bar/e-shortcut-bar.h>
#include <gal/shortcut-bar/e-shortcut-model.h>

#include <gal/a11y/e-table/gal-a11y-e-cell-registry.h>
#include <gal/a11y/e-table/gal-a11y-e-cell-text.h>
#include <gal/a11y/e-table/gal-a11y-e-cell.h>
#include <gal/a11y/e-table/gal-a11y-e-table-item-factory.h>
#include <gal/a11y/e-table/gal-a11y-e-table-item.h>
#include <gal/a11y/e-table/gal-a11y-e-table.h>
#include <gal/a11y/e-table/gal-a11y-e-tree.h>
#include <gal/a11y/e-text/gal-a11y-e-text-factory.h>
#include <gal/a11y/e-text/gal-a11y-e-text.h>

static void
flush_events (void)
{
	while (gtk_events_pending ())
		gtk_main_iteration ();
}

/* ---------------- Minimal ATK factories for headless a11y tests ---------------- */

typedef struct {
	AtkObjectFactory parent;
} TestGObjA11yFactory;
typedef struct {
	AtkObjectFactoryClass parent_class;
} TestGObjA11yFactoryClass;

static GType
test_gobj_factory_get_accessible_type (void)
{
	return ATK_TYPE_GOBJECT_ACCESSIBLE;
}

static AtkObject *
test_gobj_factory_create_accessible (GObject *obj)
{
	AtkObject *a11y = g_object_new (ATK_TYPE_GOBJECT_ACCESSIBLE, NULL);
	atk_object_initialize (a11y, obj);
	return a11y;
}

static void
test_gobj_factory_class_init (gpointer g_class, gpointer class_data)
{
	AtkObjectFactoryClass *fclass = ATK_OBJECT_FACTORY_CLASS (g_class);
	fclass->create_accessible = test_gobj_factory_create_accessible;
	fclass->get_accessible_type = test_gobj_factory_get_accessible_type;
}

static GType
test_gobj_factory_get_type (void)
{
	static gsize tid = 0;
	if (g_once_init_enter (&tid)) {
		static const GTypeInfo info = {
			sizeof (TestGObjA11yFactoryClass),
			NULL, NULL,
			test_gobj_factory_class_init,
			NULL, NULL,
			sizeof (TestGObjA11yFactory), 0, NULL, NULL
		};
		GType t = g_type_register_static (ATK_TYPE_OBJECT_FACTORY,
						  "TestGObjA11yFactory", &info, 0);
		g_once_init_leave (&tid, t);
	}
	return tid;
}

typedef struct {
	GtkAccessible parent;
} TestWidgetAccessible;
typedef struct {
	GtkAccessibleClass parent_class;
} TestWidgetAccessibleClass;

static void
test_widget_accessible_initialize (AtkObject *obj, gpointer data)
{
	GTK_ACCESSIBLE (obj)->widget = GTK_WIDGET (data);
}

static void
test_widget_accessible_class_init (gpointer g_class, gpointer class_data)
{
	ATK_OBJECT_CLASS (g_class)->initialize = test_widget_accessible_initialize;
}

static GType
test_widget_accessible_get_type (void)
{
	static gsize tid = 0;
	if (g_once_init_enter (&tid)) {
		static const GTypeInfo info = {
			sizeof (TestWidgetAccessibleClass),
			NULL, NULL,
			test_widget_accessible_class_init,
			NULL, NULL,
			sizeof (TestWidgetAccessible), 0, NULL, NULL
		};
		GType t = g_type_register_static (GTK_TYPE_ACCESSIBLE,
						  "TestWidgetAccessible", &info, 0);
		g_once_init_leave (&tid, t);
	}
	return tid;
}

typedef struct {
	AtkObjectFactory parent;
} TestWidgetA11yFactory;
typedef struct {
	AtkObjectFactoryClass parent_class;
} TestWidgetA11yFactoryClass;

static GType
test_widget_factory_get_accessible_type (void)
{
	return test_widget_accessible_get_type ();
}

static AtkObject *
test_widget_factory_create_accessible (GObject *obj)
{
	AtkObject *a11y = g_object_new (test_widget_accessible_get_type (), NULL);
	atk_object_initialize (a11y, obj);
	return a11y;
}

static void
test_widget_factory_class_init (gpointer g_class, gpointer class_data)
{
	AtkObjectFactoryClass *fclass = ATK_OBJECT_FACTORY_CLASS (g_class);
	fclass->create_accessible = test_widget_factory_create_accessible;
	fclass->get_accessible_type = test_widget_factory_get_accessible_type;
}

static GType
test_widget_factory_get_type (void)
{
	static gsize tid = 0;
	if (g_once_init_enter (&tid)) {
		static const GTypeInfo info = {
			sizeof (TestWidgetA11yFactoryClass),
			NULL, NULL,
			test_widget_factory_class_init,
			NULL, NULL,
			sizeof (TestWidgetA11yFactory), 0, NULL, NULL
		};
		GType t = g_type_register_static (ATK_TYPE_OBJECT_FACTORY,
						  "TestWidgetA11yFactory", &info, 0);
		g_once_init_leave (&tid, t);
	}
	return tid;
}

static void
setup_test_atk_factories (void)
{
	static gboolean done = FALSE;
	AtkRegistry *reg;

	if (done)
		return;
	done = TRUE;

	reg = atk_get_default_registry ();
	atk_registry_set_factory_type (reg, GNOME_TYPE_CANVAS_ITEM, test_gobj_factory_get_type ());
	atk_registry_set_factory_type (reg, GTK_TYPE_WIDGET, test_widget_factory_get_type ());
	atk_registry_set_factory_type (reg, E_TABLE_ITEM_TYPE, gal_a11y_e_table_item_factory_get_type ());
}

/* ---------------- 1. gal/util tests ---------------- */

static void
test_bit_array (void)
{
	EBitArray *eba;
	int i;

	/* Exact multiple of 32: tests delete_real across word boundary & OOB last */
	eba = e_bit_array_new (64);
	e_bit_array_change_one_row (eba, 5, TRUE);
	e_bit_array_change_one_row (eba, 31, TRUE);
	e_bit_array_change_one_row (eba, 32, TRUE);
	e_bit_array_change_one_row (eba, 33, TRUE);
	e_bit_array_change_one_row (eba, 60, TRUE);
	e_bit_array_change_one_row (eba, 63, TRUE);

	/* value_at at exact bit_count must return FALSE, not read OOB */
	g_assert_false (e_bit_array_value_at (eba, 64));
	g_assert_false (e_bit_array_value_at (eba, -1));

	/* Delete bit 0: shifts every bit down by 1, including across word boundary
	 * (bit 32 -> 31, bit 33 -> 32, bit 63 -> 62) while preserving bits 4 and 30! */
	e_bit_array_delete (eba, 0, 1);
	g_assert_cmpint (e_bit_array_bit_count (eba), ==, 63);
	for (i = 0; i < 63; i++) {
		gboolean expected = (i == 4 || i == 30 || i == 31 || i == 32 || i == 59 || i == 62);
		g_assert_cmpint (e_bit_array_value_at (eba, i), ==, expected);
	}
	g_assert_cmpint (e_bit_array_selected_count (eba), ==, 6);
	g_object_unref (eba);

	/* Test invert_selection does not set trailing unused bits */
	eba = e_bit_array_new (5);
	e_bit_array_change_one_row (eba, 0, TRUE);
	e_bit_array_invert_selection (eba);
	g_assert_cmpint (e_bit_array_selected_count (eba), ==, 4);
	g_assert_false (e_bit_array_value_at (eba, 0));
	g_assert_true (e_bit_array_value_at (eba, 4));
	g_object_unref (eba);

	/* Test selected_count with high bits in each byte (7, 15, 23, 31) */
	eba = e_bit_array_new (32);
	e_bit_array_change_one_row (eba, 7, TRUE);
	e_bit_array_change_one_row (eba, 15, TRUE);
	e_bit_array_change_one_row (eba, 23, TRUE);
	e_bit_array_change_one_row (eba, 31, TRUE);
	g_assert_cmpint (e_bit_array_selected_count (eba), ==, 4);
	g_assert_false (e_bit_array_value_at (eba, 32));
	g_object_unref (eba);
}

static int
sorter_cmp_ints (int row1, int row2, gpointer closure)
{
	const int *vals = closure;
	return vals[row1] - vals[row2];
}

static void
test_sorter_array (void)
{
	static const int vals[5] = { 30, 10, 50, 20, 40 };
	ESorterArray *esa = e_sorter_array_new (sorter_cmp_ints, (gpointer) vals);

	e_sorter_array_set_count (esa, 4);
	e_sorter_array_append (esa, 1);

	g_assert_cmpint (e_sorter_sorted_to_model (E_SORTER (esa), 0), ==, 1);
	g_assert_cmpint (e_sorter_sorted_to_model (E_SORTER (esa), 1), ==, 3);
	g_assert_cmpint (e_sorter_sorted_to_model (E_SORTER (esa), 2), ==, 0);
	g_assert_cmpint (e_sorter_sorted_to_model (E_SORTER (esa), 3), ==, 4);
	g_assert_cmpint (e_sorter_sorted_to_model (E_SORTER (esa), 4), ==, 2);
	g_assert_cmpint (e_sorter_model_to_sorted (E_SORTER (esa), 2), ==, 4);

	g_object_unref (esa);
}

static void
test_xml_utils (void)
{
	const char *xml =
		"<root>"
		"<item xml:lang=\"de\">Hallo</item>"
		"<item xml:lang=\"fr\">Bonjour</item>"
		"<item xml:lang=\"lang\">Wrong</item>"
		"</root>";
	xmlDoc *doc;
	xmlNode *root, *node;
	xmlChar *content;

	doc = xmlReadMemory (xml, (int) strlen (xml), "test.xml", NULL, 0);
	g_assert_nonnull (doc);
	root = xmlDocGetRootElement (doc);
	g_assert_nonnull (root);

	node = e_xml_get_child_by_name_by_lang (root, (const xmlChar *) "item", "fr");
	g_assert_nonnull (node);
	content = xmlNodeGetContent (node);
	g_assert_cmpstr ((const char *) content, ==, "Bonjour");
	xmlFree (content);

	xmlFreeDoc (doc);
}

static gpointer
cache_dup_str (gconstpointer key)
{
	return g_strdup (key);
}

static void
test_util_misc (void)
{
	char *tmpdir, *nested;
	char *end = NULL;
	char *num;
	char buf[32];
	struct tm tm_val;
	iconv_t ic;
	ECache *cache;

	tmpdir = g_dir_make_tmp ("gal-test-XXXXXX", NULL);
	g_assert_nonnull (tmpdir);
	nested = g_build_filename (tmpdir, "a", "b", "c", NULL);
	g_assert_cmpint (e_mkdir_hier (nested, 0700), ==, 0);
	g_assert_true (g_file_test (nested, G_FILE_TEST_IS_DIR));
	g_rmdir (nested);
	g_free (nested);
	nested = g_build_filename (tmpdir, "a", "b", NULL);
	g_rmdir (nested);
	g_free (nested);
	nested = g_build_filename (tmpdir, "a", NULL);
	g_rmdir (nested);
	g_free (nested);
	g_rmdir (tmpdir);
	g_free (tmpdir);

	g_assert_cmpfloat_with_epsilon (e_flexible_strtod ("12.5abc", &end), 12.5, 1e-6);
	g_assert_cmpstr (end, ==, "abc");

	memset (&tm_val, 0, sizeof (tm_val));
	tm_val.tm_year = 125;
	tm_val.tm_mon = 0;
	tm_val.tm_mday = 15;
	g_assert_cmpuint (e_utf8_strftime (buf, 0, "%Y", &tm_val), ==, 0);
	g_assert_cmpuint (e_utf8_strftime (buf, sizeof (buf), "%Y-%m-%d", &tm_val), >, 0);
	g_assert_cmpstr (buf, ==, "2025-01-15");

	num = e_format_number (1234567);
	g_assert_nonnull (num);
	g_assert_nonnull (strstr (num, "567"));
	g_free (num);

	ic = e_iconv_open ("UTF-8", "ISO-8859-1");
	g_assert_true (ic != (iconv_t) -1);
	e_iconv_close (ic);

	cache = e_cache_new (g_str_hash, (GCompareFunc) g_str_equal,
			     cache_dup_str, g_free, g_free, 1024, 2048);
	e_cache_insert (cache, "k1", g_strdup ("v1"), 2);
	g_assert_cmpstr (e_cache_lookup (cache, "k1"), ==, "v1");
	e_cache_unref (cache);
}

static void
tep_command_cb (ETextEventProcessor *tep, ETextEventProcessorCommand *cmd, gpointer data)
{
	ETextEventProcessorCommand *out = data;
	*out = *cmd;
}

static void
test_text_event_processor (void)
{
	ETextEventProcessor *tep = e_text_event_processor_emacs_like_new ();
	ETextEventProcessorEvent ev;
	ETextEventProcessorCommand last_cmd;

	g_signal_connect (tep, "command", G_CALLBACK (tep_command_cb), &last_cmd);

	/* Alt+b must produce E_TEP_MOVE + E_TEP_BACKWARD_WORD */
	memset (&last_cmd, 0, sizeof (last_cmd));
	last_cmd.action = E_TEP_NOP;
	memset (&ev, 0, sizeof (ev));
	ev.type = GDK_KEY_PRESS;
	ev.key.state = GDK_MOD1_MASK;
	ev.key.keyval = GDK_b;
	e_text_event_processor_handle_event (tep, &ev);
	g_assert_cmpint (last_cmd.action, ==, E_TEP_MOVE);
	g_assert_cmpint (last_cmd.position, ==, E_TEP_BACKWARD_WORD);

	/* Alt+f must produce E_TEP_MOVE + E_TEP_FORWARD_WORD */
	last_cmd.action = E_TEP_NOP;
	ev.key.keyval = GDK_f;
	e_text_event_processor_handle_event (tep, &ev);
	g_assert_cmpint (last_cmd.action, ==, E_TEP_MOVE);
	g_assert_cmpint (last_cmd.position, ==, E_TEP_FORWARD_WORD);

	/* Unmatched Ctrl+z must remain E_TEP_NOP (not uninitialized stack data) */
	last_cmd.action = E_TEP_ACTIVATE;
	ev.key.state = GDK_CONTROL_MASK;
	ev.key.keyval = GDK_z;
	e_text_event_processor_handle_event (tep, &ev);
	g_assert_cmpint (last_cmd.action, ==, E_TEP_ACTIVATE);

	g_object_unref (tep);
}

/* ---------------- 2. gal/widgets tests ---------------- */

static void
test_unicode (void)
{
	char *s;
	GString *in_str, *expected;
	GtkWidget *entry;
	int i;

	/* ISO-8859-1 fallback (ic == -1): 0xE9 must decode to UTF-8 U+00E9 ("\xc3\xa9") */
	s = e_utf8_from_iconv_string ((iconv_t) -1, "caf\xe9");
	g_assert_nonnull (s);
	g_assert_cmpstr (s, ==, "caf\xc3\xa9");
	g_free (s);

	/* Non-BMP U+1F600 ("\xf0\x9f\x98\x80") -> "\U+1f600\" (10 bytes per 4-byte char):
	 * old e_utf8_xml1_encode only allocated len*2+1 -> heap buffer overflow! */
	in_str = g_string_new ("");
	expected = g_string_new ("");
	for (i = 0; i < 32; i++) {
		g_string_append (in_str, "\xf0\x9f\x98\x80");
		g_string_append (expected, "\\U+1f600\\");
	}
	s = e_utf8_xml1_encode (in_str->str);
	g_assert_nonnull (s);
	g_assert_cmpstr (s, ==, expected->str);
	g_free (s);
	s = e_utf8_xml1_decode ("caf\\U+00e9\\");
	g_assert_cmpstr (s, ==, "caf\xc3\xa9");
	g_free (s);
	g_string_free (in_str, TRUE);
	g_string_free (expected, TRUE);

	/* e_utf8_gtk_editable_set_text with uninitialized position fixed */
	entry = gtk_entry_new ();
	g_object_ref_sink (entry);
	e_utf8_gtk_editable_set_text (GTK_EDITABLE (entry), "hello");
	g_assert_cmpstr (gtk_entry_get_text (GTK_ENTRY (entry)), ==, "hello");
	gtk_widget_destroy (entry);
	g_object_unref (entry);

	g_assert_nonnull (e_utf8_strstrcase ("Hello World", "world"));
	g_assert_nonnull (e_utf8_strstrcasedecomp ("Caf\xc3\xa9", "cafe"));
}

static void
test_categories (void)
{
	ECategoriesMasterList *cml;
	char *xml;
	int count;
	const char *icon;
	GtkWidget *dialog;
	char *cats = NULL;

	cml = e_categories_master_list_array_new ();
	g_assert_nonnull (cml);
	count = e_categories_master_list_count (cml);
	g_assert_cmpint (count, ==, 21);

	/* Verify default category icon path resolves to a real PNG under GAL_IMAGESDIR */
	icon = e_categories_master_list_nth_icon (cml, 0);
	g_assert_nonnull (icon);
	g_assert_true (g_file_test (icon, G_FILE_TEST_IS_REGULAR));

	xml = e_categories_master_list_array_to_string (E_CATEGORIES_MASTER_LIST_ARRAY (cml));
	g_assert_nonnull (xml);
	e_categories_master_list_array_from_string (E_CATEGORIES_MASTER_LIST_ARRAY (cml), xml);
	g_assert_cmpint (e_categories_master_list_count (cml), ==, 21);
	g_free (xml);

	/* Malformed XML must not crash */
	e_categories_master_list_array_from_string (E_CATEGORIES_MASTER_LIST_ARRAY (cml), "");
	e_categories_master_list_array_from_string (E_CATEGORIES_MASTER_LIST_ARRAY (cml), "<bad");
	g_object_unref (cml);

	/* ECategories dialog loads gal-categories.glade */
	dialog = e_categories_new ("Business,Personal");
	g_assert_nonnull (dialog);
	g_object_get (dialog, "categories", &cats, NULL);
	g_assert_nonnull (cats);
	g_assert_nonnull (strstr (cats, "Business"));
	g_free (cats);
	gtk_widget_destroy (dialog);
}

static gboolean
combo_pop_down_done_cb (GalComboBox *cb, GtkWidget *w, gpointer data)
{
	int *called = data;
	(*called)++;
	return TRUE;
}

static void
combo_stack_pop_cb (GalComboStack *cs, gint num, gpointer data)
{
	int *popped = data;
	*popped = num;
}

static void
test_popup_and_combo (void)
{
	static EPopupMenu submenu[] = {
		E_POPUP_ITEM ("Sub Item", NULL, 0),
		E_POPUP_TERMINATOR
	};
	static EPopupMenu menu_items[] = {
		E_POPUP_ITEM ("First", NULL, 0),
		E_POPUP_SUBMENU ("More", submenu, 0),
		E_POPUP_SEPARATOR,
		E_POPUP_TERMINATOR
	};
	GtkMenu *menu;
	GtkWidget *menu_ptr;
	GtkWidget *win, *cb, *pop, *stack;
	int pop_done_called = 0;
	int popped_num = -1;

	/* Popup menu must finalize cleanly on selection-done with 0 leak */
	menu = e_popup_menu_create_with_domain (menu_items, 0, 0, NULL, "gal-2.4");
	g_assert_nonnull (menu);
	menu_ptr = GTK_WIDGET (menu);
	g_object_add_weak_pointer (G_OBJECT (menu), (gpointer *) &menu_ptr);
	e_auto_kill_popup_menu_on_selection_done (menu);
	g_signal_emit_by_name (menu, "selection-done");
	g_assert_null (menu_ptr);

	/* GalComboBox: pop_down_done returning TRUE must cleanly dispose pop_down_widget
	 * without g_object_unref(NULL) critical */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	pop = gtk_label_new ("Popup");
	cb = gal_combo_box_new (gtk_label_new ("Display"), pop);
	g_signal_connect (cb, "pop_down_done", G_CALLBACK (combo_pop_down_done_cb), &pop_done_called);
	gtk_container_add (GTK_CONTAINER (win), cb);
	gtk_widget_show_all (win);
	flush_events ();
	gal_combo_box_popup_hide (GAL_COMBO_BOX (cb));
	g_assert_cmpint (pop_done_called, ==, 1);
	/* Calling popup_hide again after pop_down_widget is NULL must not warn/crash */
	gal_combo_box_popup_hide (GAL_COMBO_BOX (cb));
	gtk_widget_destroy (win);

	/* GalComboStack: "pop" signal must work cleanly (old code used GalComboBoxClass offset) */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	stack = gal_combo_stack_new (GTK_STOCK_UNDO, FALSE);
	g_signal_connect (stack, "pop", G_CALLBACK (combo_stack_pop_cb), &popped_num);
	gtk_container_add (GTK_CONTAINER (win), stack);
	gtk_widget_show_all (win);
	gal_combo_stack_push_item (GAL_COMBO_STACK (stack), "Step 1");
	gal_combo_stack_push_item (GAL_COMBO_STACK (stack), "Step 2");
	gal_combo_stack_pop (GAL_COMBO_STACK (stack), 1);
	g_assert_cmpint (popped_num, ==, 1);
	gtk_widget_destroy (win);
}

static void
test_file_selection (void)
{
	GtkWidget *fs;
	char **names;

	/* On old code, GTK_CLIST(file_list) crashed/criticalled on GTK 2's GtkTreeView */
	fs = e_file_selection_new ("Select Files");
	g_assert_nonnull (fs);
	g_object_set (fs, "multiple", TRUE, NULL);
	g_object_set (fs, "multiple", FALSE, NULL);
	g_object_set (fs, "multiple", TRUE, NULL);
	names = e_file_selection_get_filenames (E_FILE_SELECTION (fs));
	g_strfreev (names);
	gtk_widget_destroy (fs);
}

static void
test_colors_and_cursors (void)
{
	ColorGroup *cg;
	GtkWidget *palette;

	e_cursors_init ();
	cg = color_group_fetch ("test-group", NULL);
	g_assert_nonnull (cg);
	palette = color_palette_new ("Default", NULL, cg);
	g_assert_nonnull (palette);
	g_object_ref_sink (palette);
	gtk_widget_destroy (palette);
	g_object_unref (palette);
	e_cursors_shutdown ();
}

/* ---------------- 3. gal/e-table tests ---------------- */

static void
test_cell_progress (void)
{
	/* Old code double-freed eprog->image via gdk_pixbuf_unref + g_free */
	ECell *cell = e_cell_progress_new (0, 100, 40, 16);
	g_assert_nonnull (cell);
	g_object_ref_sink (cell);
	e_cell_progress_set_padding (E_CELL_PROGRESS (cell), 2);
	e_cell_progress_set_border (E_CELL_PROGRESS (cell), 1);
	e_cell_progress_set_color (E_CELL_PROGRESS (cell), 0x10, 0x80, 0x20);
	g_object_run_dispose (G_OBJECT (cell));
	g_object_run_dispose (G_OBJECT (cell));
	g_object_unref (cell);
}

typedef struct {
	int rows;
	GdkPixbuf *pb;
	gboolean oob_hit;
} PixbufModelData;

static int
pb_col_count (ETableModel *etm, void *data)
{
	return 1;
}

static int
pb_row_count (ETableModel *etm, void *data)
{
	PixbufModelData *d = data;
	return d->rows;
}

static void *
pb_value_at (ETableModel *etm, int col, int row, void *data)
{
	PixbufModelData *d = data;
	if (row < 0 || row >= d->rows) {
		d->oob_hit = TRUE;
		return NULL;
	}
	return d->pb;
}

static void
test_cell_pixbuf (void)
{
	PixbufModelData data;
	ETableModel *model;
	ECell *cell;
	ECellView view;
	int max_w;

	data.rows = 2;
	data.pb = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 24, 16);
	data.oob_hit = FALSE;

	model = e_table_simple_new (pb_col_count, pb_row_count, NULL,
				    pb_value_at, NULL, NULL, NULL, NULL,
				    NULL, NULL, NULL, NULL, NULL, &data);
	cell = e_cell_pixbuf_new ();
	g_object_ref_sink (cell);
	memset (&view, 0, sizeof (view));
	view.ecell = cell;
	view.e_table_model = model;

	max_w = e_cell_max_width (&view, 0, 0);
	g_assert_false (data.oob_hit);
	g_assert_cmpint (max_w, ==, 24);

	g_object_unref (cell);
	g_object_unref (model);
	g_object_unref (data.pb);
}

static void *
date_value_at (ETableModel *etm, int col, int row, void *data)
{
	return data;
}

static int
date_col_count (ETableModel *etm, void *data)
{
	return 1;
}

static int
date_row_count (ETableModel *etm, void *data)
{
	return 1;
}

static void
test_cell_date (void)
{
	/* 2050-06-15 12:00:00 UTC (> INT32_MAX, overflows 32-bit GPOINTER_TO_INT) */
	gintptr future_ts = (gintptr) 2538907200LL;
	ETableModel *model;
	ECell *cell;
	char *text;

	model = e_table_simple_new (date_col_count, date_row_count, NULL,
				    date_value_at, NULL, NULL, NULL, NULL,
				    NULL, NULL, NULL, NULL, NULL, (void *) future_ts);
	cell = e_cell_date_new (NULL, GTK_JUSTIFY_LEFT);
	g_object_ref_sink (cell);
	text = e_cell_text_get_text (E_CELL_TEXT (cell), model, 0, 0);
	g_assert_nonnull (text);
	g_assert_nonnull (strstr (text, "2050"));
	e_cell_text_free_text (E_CELL_TEXT (cell), text);

	g_object_unref (cell);
	g_object_unref (model);
}

static void *
without_get_key (ETableModel *source, int row, void *closure)
{
	return e_table_model_value_at (source, 0, row);
}

static void *
without_dup_key (const void *key, void *closure)
{
	return g_strdup (key);
}

static void
without_free_key (void *key, void *closure)
{
	g_free (key);
}

static void
test_table_without (void)
{
	static ETableMemoryStoreColumnInfo cols[] = {
		E_TABLE_MEMORY_STORE_STRING,
		E_TABLE_MEMORY_STORE_TERMINATOR
	};
	ETableModel *store = e_table_memory_store_new (cols);
	ETableModel *etw;
	gboolean seen_b = FALSE, seen_c = FALSE, seen_x = FALSE;
	int i, n;

	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 0, NULL, "a");
	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 1, NULL, "b");
	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 2, NULL, "c");

	etw = e_table_without_new (store, g_str_hash, (GCompareFunc) g_str_equal,
				   without_get_key, without_dup_key, NULL, without_free_key, NULL);
	e_table_without_show_all (E_TABLE_WITHOUT (etw));
	e_table_without_hide (E_TABLE_WITHOUT (etw), "a");
	g_assert_cmpint (e_table_model_row_count (etw), ==, 2);

	/* Insert "x" at model row 1 (which is equal to map_table[0] == 1!).
	 * Old code tested `map_table[i] > model_row` instead of `>=`, so map_table[0]
	 * stayed 1 ("x") and "b" vanished while "x" appeared twice! */
	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 1, NULL, "x");

	n = e_table_model_row_count (etw);
	g_assert_cmpint (n, ==, 3);
	for (i = 0; i < n; i++) {
		const char *v = e_table_model_value_at (etw, 0, i);
		if (g_strcmp0 (v, "b") == 0)
			seen_b = TRUE;
		else if (g_strcmp0 (v, "c") == 0)
			seen_c = TRUE;
		else if (g_strcmp0 (v, "x") == 0)
			seen_x = TRUE;
		else
			g_assert_not_reached ();
	}
	g_assert_true (seen_b);
	g_assert_true (seen_c);
	g_assert_true (seen_x);

	g_object_unref (etw);
	g_object_unref (store);
}

static const char *TABLE_SPEC =
	"<ETableSpecification cursor-mode=\"line\" selection-mode=\"browse\" draw-focus=\"true\" allow-grouping=\"true\">"
	"  <ETableColumn model_col=\"0\" _title=\"Name\" expansion=\"1.0\" minimum_width=\"20\" resizable=\"true\" cell=\"string\" compare=\"string\"/>"
	"  <ETableColumn model_col=\"1\" _title=\"Group\" expansion=\"1.0\" minimum_width=\"20\" resizable=\"true\" cell=\"string\" compare=\"string\"/>"
	"  <ETableColumn model_col=\"2\" _title=\"Note\" expansion=\"1.0\" minimum_width=\"20\" resizable=\"true\" cell=\"string\" compare=\"string\"/>"
	"  <ETableState>"
	"    <column source=\"0\"/>"
	"    <column source=\"1\"/>"
	"    <column source=\"2\"/>"
	"    <grouping></grouping>"
	"  </ETableState>"
	"</ETableSpecification>";

static void
test_table_and_glade (void)
{
	static ETableMemoryStoreColumnInfo cols[] = {
		E_TABLE_MEMORY_STORE_STRING,
		E_TABLE_MEMORY_STORE_STRING,
		E_TABLE_MEMORY_STORE_STRING,
		E_TABLE_MEMORY_STORE_TERMINATOR
	};
	ETableSpecification *spec;
	ETableState *state;
	ETableModel *store;
	ETableExtras *extras;
	GtkWidget *win, *scrolled, *chooser;
	ETable *table;
	ETableConfig *config;
	char *state_xml;

	/* Malformed spec/state XML must return FALSE without crashing */
	spec = e_table_specification_new ();
	g_assert_false (e_table_specification_load_from_string (spec, ""));
	g_assert_false (e_table_specification_load_from_string (spec, "<bad"));
	g_assert_true (e_table_specification_load_from_string (spec, TABLE_SPEC));

	state = e_table_state_new ();
	e_table_state_load_from_string (state, "");
	e_table_state_load_from_string (state, "<bad");
	g_object_unref (state);

	store = e_table_memory_store_new (cols);
	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 0, NULL, "Alice", "G1", "n1");
	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 1, NULL, "Bob", "G2", "n2");

	extras = e_table_extras_new ();
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	scrolled = e_table_scrolled_new (store, extras, TABLE_SPEC, NULL);
	gtk_container_add (GTK_CONTAINER (win), scrolled);
	gtk_widget_show_all (win);
	flush_events ();

	table = e_table_scrolled_get_table (E_TABLE_SCROLLED (scrolled));
	g_assert_nonnull (table);
	state_xml = e_table_get_state (table);
	g_assert_nonnull (state_xml);
	g_free (state_xml);

	/* ETableConfig loads e-table-config.glade and self-unrefs on dialog destroy */
	state = e_table_get_state_object (table);
	config = e_table_config_new ("Customize", spec, state, NULL);
	g_assert_nonnull (config);
	g_assert_nonnull (config->dialog_toplevel);
	{
		ETableConfig *cfg_weak = config;
		g_object_add_weak_pointer (G_OBJECT (config), (gpointer *) &cfg_weak);
		gtk_widget_destroy (config->dialog_toplevel);
		g_assert_null (cfg_weak);
	}
	g_object_unref (state);

	/* ETableFieldChooser loads e-table-field-chooser.glade */
	chooser = e_table_field_chooser_new ();
	g_assert_nonnull (chooser);
	g_object_ref_sink (chooser);
	gtk_widget_destroy (chooser);
	g_object_unref (chooser);

	gtk_widget_destroy (win);
	g_object_unref (extras);
	g_object_unref (store);
	g_object_unref (spec);
}

static GdkPixbuf *
tree_icon_at (ETreeModel *etm, ETreePath path, void *model_data)
{
	return NULL;
}

static int
tree_col_count (ETreeModel *etm, void *model_data)
{
	return 1;
}

static gboolean
tree_has_save_id (ETreeModel *etm, void *model_data)
{
	return FALSE;
}

static char *
tree_get_save_id (ETreeModel *etm, ETreePath path, void *model_data)
{
	return NULL;
}

static gboolean
tree_has_get_node_by_id (ETreeModel *etm, void *model_data)
{
	return FALSE;
}

static ETreePath
tree_get_node_by_id (ETreeModel *etm, const char *save_id, void *model_data)
{
	return NULL;
}

static void *
tree_value_at (ETreeModel *etm, ETreePath path, int col, void *model_data)
{
	return e_tree_memory_node_get_data (E_TREE_MEMORY (etm), path);
}

static void
tree_set_value_at (ETreeModel *etm, ETreePath path, int col, const void *val, void *model_data)
{
}

static gboolean
tree_is_editable (ETreeModel *etm, ETreePath path, int col, void *model_data)
{
	return FALSE;
}

static void *
tree_dup_val (ETreeModel *etm, int col, const void *val, void *model_data)
{
	return g_strdup (val);
}

static void
tree_free_val (ETreeModel *etm, int col, void *val, void *model_data)
{
	g_free (val);
}

static void *
tree_init_val (ETreeModel *etm, int col, void *model_data)
{
	return g_strdup ("");
}

static gboolean
tree_val_is_empty (ETreeModel *etm, int col, const void *val, void *model_data)
{
	return !val || !*(const char *) val;
}

static char *
tree_val_to_str (ETreeModel *etm, int col, const void *val, void *model_data)
{
	return g_strdup (val ? val : "");
}

static gboolean
tree_white_space_cb (ETree *tree, GdkEvent *ev, gpointer data)
{
	GdkEventType *got = data;
	*got = ev ? ev->type : GDK_NOTHING;
	return TRUE;
}

typedef struct {
	int row;
	ETreePath path;
	int col;
	GdkDragContext *ctx;
	int count;
} TreeDragCapture;

static void
tree_drag_cb (ETree *tree, int row, ETreePath path, int col, GdkDragContext *ctx, gpointer data)
{
	TreeDragCapture *cap = data;
	cap->row = row;
	cap->path = path;
	cap->col = col;
	cap->ctx = ctx;
	cap->count++;
}

static void
test_tree_sorted_and_signals (void)
{
	static const char *TREE_SPEC =
		"<ETableSpecification cursor-mode=\"line\" selection-mode=\"browse\" draw-focus=\"true\">"
		"  <ETableColumn model_col=\"0\" _title=\"Subject\" expansion=\"1.0\" minimum_width=\"20\" resizable=\"true\" cell=\"tree-string\" compare=\"string\"/>"
		"  <ETableState>"
		"    <column source=\"0\"/>"
		"    <grouping><leaf column=\"0\" ascending=\"true\"/></grouping>"
		"  </ETableState>"
		"</ETableSpecification>";
	static const char *items[10] = { "j", "i", "h", "g", "f", "e", "d", "c", "b", "a" };
	static const char *sorted[10] = { "a", "b", "c", "d", "e", "f", "g", "h", "i", "j" };
	ETreeModel *mem;
	ETreePath root, child;
	ETableSpecification *spec;
	ETableExtras *extras;
	ETableHeader *header;
	ETreeSorted *ets;
	GtkWidget *win, *scrolled;
	ETree *tree;
	GdkEvent ev;
	GdkEventType got_ev_type = GDK_NOTHING;
	gboolean ws_ret = FALSE;
	TreeDragCapture cap_begin = { -1, NULL, -1, NULL, 0 };
	TreeDragCapture cap_end = { -1, NULL, -1, NULL, 0 };
	int i;

	mem = e_tree_memory_callbacks_new (tree_icon_at, tree_col_count,
					   tree_has_save_id, tree_get_save_id,
					   tree_has_get_node_by_id, tree_get_node_by_id,
					   tree_value_at, tree_set_value_at,
					   tree_is_editable, tree_dup_val, tree_free_val,
					   tree_init_val, tree_val_is_empty, tree_val_to_str,
					   NULL);
	root = e_tree_memory_node_insert (E_TREE_MEMORY (mem), NULL, 0, "root");

	spec = e_table_specification_new ();
	g_assert_true (e_table_specification_load_from_string (spec, TREE_SPEC));
	extras = e_table_extras_new ();
	header = e_table_spec_to_full_header (spec, extras);
	ets = e_tree_sorted_new (mem, header, spec->state->sort_info);

	/* Insert first node and query children so root->children is realized (num_children != -1),
	 * then insert remaining 9 nodes in reverse order (flushing idle to stay <= ETS_INSERT_MAX)
	 * so every insert hits e_table_sorting_utils_tree_insert + memmove in ets_proxy_node_inserted! */
	e_tree_memory_node_insert (E_TREE_MEMORY (mem), root, -1, (gpointer) items[0]);
	g_assert_nonnull (e_tree_model_node_get_first_child (E_TREE_MODEL (ets),
							     e_tree_model_get_root (E_TREE_MODEL (ets))));
	flush_events ();
	for (i = 1; i < 10; i++) {
		e_tree_memory_node_insert (E_TREE_MEMORY (mem), root, -1, (gpointer) items[i]);
		flush_events ();
	}

	child = e_tree_model_node_get_first_child (E_TREE_MODEL (ets),
						   e_tree_model_get_root (E_TREE_MODEL (ets)));
	for (i = 0; i < 10; i++) {
		const char *val;
		g_assert_nonnull (child);
		val = e_tree_model_value_at (E_TREE_MODEL (ets), child, 0);
		g_assert_cmpstr (val, ==, sorted[i]);
		child = e_tree_model_node_get_next (E_TREE_MODEL (ets), child);
	}
	g_assert_null (child);

	g_object_unref (ets);
	g_object_unref (header);

	/* Test ETreeScrolled + ETree signal marshalers (set_scroll_adjustments,
	 * white_space_event, tree_drag_begin, tree_drag_end) */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	scrolled = e_tree_scrolled_new (mem, extras, TREE_SPEC, NULL);
	gtk_container_add (GTK_CONTAINER (win), scrolled);
	gtk_widget_show_all (win);
	flush_events ();

	tree = e_tree_scrolled_get_tree (E_TREE_SCROLLED (scrolled));
	g_assert_nonnull (tree);

	g_signal_connect (tree, "white_space_event", G_CALLBACK (tree_white_space_cb), &got_ev_type);
	memset (&ev, 0, sizeof (ev));
	ev.type = GDK_BUTTON_PRESS;
	ev.button.button = 1;
	g_signal_emit_by_name (tree, "white_space_event", &ev, &ws_ret);
	g_assert_true (ws_ret);
	g_assert_cmpint (got_ev_type, ==, GDK_BUTTON_PRESS);

	g_signal_connect (tree, "tree_drag_begin", G_CALLBACK (tree_drag_cb), &cap_begin);
	g_signal_connect (tree, "tree_drag_end", G_CALLBACK (tree_drag_cb), &cap_end);
	g_signal_emit_by_name (tree, "tree_drag_begin", 2, root, 1, NULL);
	g_signal_emit_by_name (tree, "tree_drag_end", 3, root, 0, NULL);
	g_assert_cmpint (cap_begin.count, ==, 1);
	g_assert_cmpint (cap_begin.row, ==, 2);
	g_assert_true (cap_begin.path == root);
	g_assert_cmpint (cap_begin.col, ==, 1);
	g_assert_cmpint (cap_end.count, ==, 1);
	g_assert_cmpint (cap_end.row, ==, 3);
	g_assert_true (cap_end.path == root);
	g_assert_cmpint (cap_end.col, ==, 0);

	gtk_widget_destroy (win);
	g_object_unref (extras);
	g_object_unref (spec);
	g_object_unref (mem);
}

/* ---------------- 4. gal/e-text tests ---------------- */

typedef struct {
	guint keyval;
	guint state;
	int count;
} KeypressCapture;

static void
etext_keypress_cb (EText *text, guint keyval, guint state, gpointer data)
{
	KeypressCapture *cap = data;
	cap->keyval = keyval;
	cap->state = state;
	cap->count++;
}

static void
test_etext_and_signals (void)
{
	GtkWidget *win, *canvas, *entry, *comp_view;
	GnomeCanvasItem *item;
	ECompletion *comp;
	char *got = NULL;
	KeypressCapture cap = { 0, 0, 0 };

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	canvas = gnome_canvas_new ();
	gtk_container_add (GTK_CONTAINER (win), canvas);
	item = gnome_canvas_item_new (gnome_canvas_root (GNOME_CANVAS (canvas)),
				      e_text_get_type (),
				      "text", "Hello caf\xc3\xa9",
				      "editable", TRUE,
				      NULL);
	gtk_widget_show_all (win);
	flush_events ();

	g_object_get (item, "text", &got, NULL);
	g_assert_cmpstr (got, ==, "Hello caf\xc3\xa9");
	g_free (got);

	/* Verify "keypress" signal marshaler delivers exact (guint, guint) */
	g_signal_connect (item, "keypress", G_CALLBACK (etext_keypress_cb), &cap);
	g_signal_emit_by_name (item, "keypress", (guint) GDK_a, (guint) GDK_CONTROL_MASK);
	g_assert_cmpint (cap.count, ==, 1);
	g_assert_cmpuint (cap.keyval, ==, GDK_a);
	g_assert_cmpuint (cap.state, ==, GDK_CONTROL_MASK);

	gtk_widget_destroy (win);

	/* EEntry and ECompletionView smoke */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	entry = e_entry_new ();
	gtk_container_add (GTK_CONTAINER (win), entry);
	gtk_widget_show_all (win);
	flush_events ();
	gtk_widget_destroy (win);

	comp = g_object_new (e_completion_get_type (), NULL);
	g_object_ref_sink (comp);
	comp_view = e_completion_view_new (comp);
	g_assert_nonnull (comp_view);
	g_object_ref_sink (comp_view);
	gtk_widget_destroy (comp_view);
	g_object_unref (comp_view);
	g_object_unref (comp);
}

/* ---------------- 5. gal/menus tests ---------------- */

static void
test_menus_views (void)
{
	char *tmpdir, *sysdir, *locdir;
	ETableSpecification *spec;
	GalViewCollection *col;
	GalViewFactory *factory;
	GalView *view;
	GalViewInstance *inst;
	GtkWidget *new_dlg, *def_dlg, *save_dlg;
	char *name = NULL;

	tmpdir = g_dir_make_tmp ("gal-views-XXXXXX", NULL);
	g_assert_nonnull (tmpdir);
	sysdir = g_build_filename (tmpdir, "system", NULL);
	locdir = g_build_filename (tmpdir, "local", NULL);
	g_mkdir_with_parents (sysdir, 0700);
	g_mkdir_with_parents (locdir, 0700);

	spec = e_table_specification_new ();
	g_assert_true (e_table_specification_load_from_string (spec, TABLE_SPEC));
	factory = gal_view_factory_etable_new (spec);

	col = gal_view_collection_new ();
	gal_view_collection_set_title (col, "Test Views");
	gal_view_collection_add_factory (col, factory);
	gal_view_collection_set_storage_directories (col, sysdir, locdir);
	gal_view_collection_load (col);

	view = gal_view_etable_new (spec, "Default View");
	gal_view_collection_append (col, view);

	/* GalViewNewDialog: PROP_NAME set_property crashed on uninitialized GtkWidget *entry */
	new_dlg = gal_view_new_dialog_new (col);
	g_assert_nonnull (new_dlg);
	g_object_set (new_dlg, "name", "My Custom View", NULL);
	g_object_get (new_dlg, "name", &name, NULL);
	g_assert_cmpstr (name, ==, "My Custom View");
	g_free (name);
	gtk_widget_destroy (new_dlg);

	/* GalDefineViewsDialog loads gal-define-views.glade */
	def_dlg = gal_define_views_dialog_new (col);
	g_assert_nonnull (def_dlg);
	gtk_widget_destroy (def_dlg);

	/* GalViewInstance + GalViewInstanceSaveAsDialog + idempotent double dispose */
	inst = gal_view_instance_new (col, "test-instance");
	g_assert_nonnull (inst);
	save_dlg = gal_view_instance_save_as_dialog_new (inst);
	g_assert_nonnull (save_dlg);
	gtk_widget_destroy (save_dlg);

	/* Double dispose on GalViewInstance must NOT double-free or warn */
	g_object_run_dispose (G_OBJECT (inst));
	g_object_run_dispose (G_OBJECT (inst));
	g_object_unref (inst);

	g_object_unref (view);
	g_object_unref (col);
	g_object_unref (spec);

	/* Cleanup temp dirs */
	{
		GDir *d = g_dir_open (locdir, 0, NULL);
		const char *fn;
		while (d && (fn = g_dir_read_name (d)) != NULL) {
			char *p = g_build_filename (locdir, fn, NULL);
			g_unlink (p);
			g_free (p);
		}
		if (d)
			g_dir_close (d);
	}
	g_rmdir (locdir);
	g_rmdir (sysdir);
	g_rmdir (tmpdir);
	g_free (locdir);
	g_free (sysdir);
	g_free (tmpdir);
}

/* ---------------- 6. gal/shortcut-bar tests ---------------- */

static void
test_shortcut_bar (void)
{
	EShortcutModel *model;
	GtkWidget *win, *bar;
	GdkPixbuf *pb, *got_pb = NULL;
	char *url = NULL, *name = NULL;
	int g_idx, i_idx;

	model = e_shortcut_model_new ();
	g_object_ref_sink (model);
	g_idx = e_shortcut_model_add_group (model, -1, "Main");
	g_assert_cmpint (g_idx, ==, 0);
	i_idx = e_shortcut_model_add_item (model, g_idx, -1, "file:///home", "Home", NULL);
	g_assert_cmpint (i_idx, ==, 0);

	/* Update item from NULL image to non-NULL GdkPixbuf:
	 * old code tested `if (item->image != NULL)` after freeing old image,
	 * so new image was NEVER stored! */
	pb = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 16, 16);
	e_shortcut_model_update_item (model, g_idx, i_idx, "file:///tmp", "Temp", pb);

	e_shortcut_model_get_item_info (model, g_idx, i_idx, &url, &name, &got_pb);
	g_assert_cmpstr (url, ==, "file:///tmp");
	g_assert_cmpstr (name, ==, "Temp");
	g_assert_true (got_pb == pb);
	g_free (url);
	g_free (name);
	if (got_pb)
		g_object_unref (got_pb);

	/* Update back to NULL image */
	e_shortcut_model_update_item (model, g_idx, i_idx, "file:///var", "Var", NULL);
	got_pb = (GdkPixbuf *) 0x1;
	url = name = NULL;
	e_shortcut_model_get_item_info (model, g_idx, i_idx, &url, &name, &got_pb);
	g_assert_null (got_pb);
	g_free (url);
	g_free (name);

	/* EShortcutBar realized with model */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	bar = e_shortcut_bar_new ();
	e_shortcut_bar_set_model (E_SHORTCUT_BAR (bar), model);
	gtk_container_add (GTK_CONTAINER (win), bar);
	gtk_widget_show_all (win);
	flush_events ();
	gtk_widget_destroy (win);

	g_object_unref (pb);
	g_object_unref (model);
}

/* ---------------- 7. gal/a11y tests ---------------- */

typedef struct {
	ECell parent;
} TestCustomCell;
typedef struct {
	ECellClass parent_class;
} TestCustomCellClass;

static GType
test_custom_cell_get_type (void)
{
	static gsize tid = 0;
	if (g_once_init_enter (&tid)) {
		static const GTypeInfo info = {
			sizeof (TestCustomCellClass),
			NULL, NULL, NULL, NULL, NULL,
			sizeof (TestCustomCell), 0, NULL, NULL
		};
		GType t = g_type_register_static (E_CELL_TYPE, "TestCustomCell", &info, 0);
		g_once_init_leave (&tid, t);
	}
	return tid;
}

static AtkObject *
test_custom_cell_a11y_factory (ETableItem *item, ECellView *cell_view, AtkObject *parent,
			       int model_col, int view_col, int row)
{
	AtkObject *obj = g_object_new (ATK_TYPE_NO_OP_OBJECT, NULL);
	atk_object_set_name (obj, "custom-cell-ok");
	return obj;
}

static void
a11y_col_deleted_cb (AtkTable *table, gint col, gint num, gpointer data)
{
	gint *out_col = data;
	*out_col = col;
}

static void
test_a11y_registry_and_table (void)
{
	static ETableMemoryStoreColumnInfo cols[] = {
		E_TABLE_MEMORY_STORE_STRING,
		E_TABLE_MEMORY_STORE_STRING,
		E_TABLE_MEMORY_STORE_STRING,
		E_TABLE_MEMORY_STORE_TERMINATOR
	};
	static const char *GROUPED_SPEC =
		"<ETableSpecification cursor-mode=\"line\" selection-mode=\"browse\" draw-focus=\"true\" allow-grouping=\"true\">"
		"  <ETableColumn model_col=\"0\" _title=\"Name\" expansion=\"1.0\" minimum_width=\"20\" resizable=\"true\" cell=\"string\" compare=\"string\"/>"
		"  <ETableColumn model_col=\"1\" _title=\"Group\" expansion=\"1.0\" minimum_width=\"20\" resizable=\"true\" cell=\"string\" compare=\"string\"/>"
		"  <ETableColumn model_col=\"2\" _title=\"Note\" expansion=\"1.0\" minimum_width=\"20\" resizable=\"true\" cell=\"string\" compare=\"string\"/>"
		"  <ETableState>"
		"    <column source=\"0\"/>"
		"    <column source=\"1\"/>"
		"    <column source=\"2\"/>"
		"    <grouping><group column=\"1\" ascending=\"true\"/></grouping>"
		"  </ETableState>"
		"</ETableSpecification>";
	GalA11yECellRegistry *reg;
	ECell *custom_cell;
	ECellView fake_view;
	AtkObject *custom_a11y;
	ETableModel *store;
	ETableExtras *extras;
	GtkWidget *win, *scrolled;
	ETable *table;
	AtkObject *table_a11y, *item_a11y, *cell_a11y, *child1;
	AtkObject *cell_weak;
	gint n_children;

	setup_test_atk_factories ();

	/* 1. GalA11yECellRegistry with 64-bit dynamic GType */
	reg = g_object_new (GAL_A11Y_TYPE_E_CELL_REGISTRY, NULL);
	gal_a11y_e_cell_registry_add_cell_type (reg, test_custom_cell_get_type (),
						test_custom_cell_a11y_factory);
	custom_cell = g_object_new (test_custom_cell_get_type (), NULL);
	g_object_ref_sink (custom_cell);
	memset (&fake_view, 0, sizeof (fake_view));
	fake_view.ecell = custom_cell;
	custom_a11y = gal_a11y_e_cell_registry_get_object (reg, NULL, &fake_view, NULL, 0, 0, 0);
	g_assert_nonnull (custom_a11y);
	g_assert_cmpstr (atk_object_get_name (custom_a11y), ==, "custom-cell-ok");
	g_object_unref (custom_a11y);
	g_object_unref (custom_cell);
	g_object_unref (reg);

	/* 2. GalA11yETable + GalA11yETableItem + header structure_changed (remove/move) */
	store = e_table_memory_store_new (cols);
	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 0, NULL, "Alice", "G1", "n1");
	e_table_memory_store_insert (E_TABLE_MEMORY_STORE (store), 1, NULL, "Bob", "G2", "n2");
	extras = e_table_extras_new ();

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	scrolled = e_table_scrolled_new (store, extras, TABLE_SPEC, NULL);
	gtk_container_add (GTK_CONTAINER (win), scrolled);
	gtk_widget_show_all (win);
	flush_events ();

	table = e_table_scrolled_get_table (E_TABLE_SCROLLED (scrolled));
	table_a11y = gal_a11y_e_table_new (G_OBJECT (table));
	g_assert_nonnull (table_a11y);
	item_a11y = atk_object_ref_accessible_child (table_a11y, 0);
	g_assert_nonnull (item_a11y);
	g_assert_true (GAL_A11Y_IS_E_TABLE_ITEM (item_a11y));

	/* Ref a text cell and unref it: must actually finalize (not leak via ecell self-ref!) */
	cell_a11y = atk_table_ref_at (ATK_TABLE (item_a11y), 0, 0);
	g_assert_nonnull (cell_a11y);
	g_assert_true (GAL_A11Y_IS_E_CELL_TEXT (cell_a11y));
	g_assert_cmpstr (atk_object_get_name (cell_a11y), ==, "Alice");
	cell_weak = cell_a11y;
	g_object_add_weak_pointer (G_OBJECT (cell_a11y), (gpointer *) &cell_weak);
	g_object_unref (cell_a11y);
	g_assert_null (cell_weak);

	/* Remove column 0 -> triggers eti_header_structure_changed:
	 * must emit column-deleted for column 0 (old swapped i/j failed to match cols
	 * and wrote prev_state[j] OOB!), then re-add column 0. */
	{
		gint deleted_col = -1;
		ETableCol *removed_col = e_table_header_get_column (table->full_header, 0);
		g_signal_connect (item_a11y, "column-deleted",
				  G_CALLBACK (a11y_col_deleted_cb), &deleted_col);
		e_table_header_remove (table->header, 0);
		flush_events ();
		g_assert_cmpint (deleted_col, ==, 0);
		e_table_header_add_column (table->header, removed_col, 0);
		flush_events ();
	}

	g_object_unref (item_a11y);
	g_object_unref (table_a11y);
	gtk_widget_destroy (win);

	/* 3. Grouped GalA11yETable with use_click_to_add = FALSE: last group child must NOT be NULL! */
	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	scrolled = e_table_scrolled_new (store, extras, GROUPED_SPEC, NULL);
	gtk_container_add (GTK_CONTAINER (win), scrolled);
	gtk_widget_show_all (win);
	flush_events ();

	table = e_table_scrolled_get_table (E_TABLE_SCROLLED (scrolled));
	table_a11y = gal_a11y_e_table_new (G_OBJECT (table));
	flush_events ();
	n_children = atk_object_get_n_accessible_children (table_a11y);
	g_assert_cmpint (n_children, ==, 2);
	child1 = atk_object_ref_accessible_child (table_a11y, 1);
	g_assert_nonnull (child1);
	g_object_unref (child1);
	g_object_unref (table_a11y);
	gtk_widget_destroy (win);

	g_object_unref (extras);
	g_object_unref (store);
}

static void
test_a11y_etext (void)
{
	GtkWidget *win, *canvas;
	GnomeCanvasItem *item;
	AtkObjectFactory *factory;
	AtkObject *a11y;
	ETextModel *model = NULL;
	guint refs_before, refs_after;
	char *txt;
	gint pos = 5;

	setup_test_atk_factories ();

	win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	canvas = gnome_canvas_new ();
	gtk_container_add (GTK_CONTAINER (win), canvas);
	item = gnome_canvas_item_new (gnome_canvas_root (GNOME_CANVAS (canvas)),
				      e_text_get_type (),
				      "text", "h\xc3\xa9llo world",
				      "editable", TRUE,
				      NULL);
	gtk_widget_show_all (win);
	flush_events ();

	factory = g_object_new (gal_a11y_e_text_factory_get_type (), NULL);
	a11y = atk_object_factory_create_accessible (factory, G_OBJECT (item));
	g_assert_nonnull (a11y);
	g_assert_true (GAL_A11Y_IS_E_TEXT (a11y));

	/* Check ETextModel refcount is not leaked by ATK text calls */
	g_object_get (item, "model", &model, NULL);
	g_assert_nonnull (model);
	refs_before = G_OBJECT (model)->ref_count;

	g_assert_cmpint (atk_text_get_character_count (ATK_TEXT (a11y)), ==, 11);
	txt = atk_text_get_text (ATK_TEXT (a11y), 0, 5);
	g_assert_cmpstr (txt, ==, "h\xc3\xa9llo");
	g_free (txt);

	atk_editable_text_insert_text (ATK_EDITABLE_TEXT (a11y), "!", 1, &pos);
	txt = atk_text_get_text (ATK_TEXT (a11y), 0, 6);
	g_assert_cmpstr (txt, ==, "h\xc3\xa9llo!");
	g_free (txt);

	refs_after = G_OBJECT (model)->ref_count;
	g_assert_cmpuint (refs_after, ==, refs_before);

	g_object_unref (model);
	g_object_unref (a11y);
	g_object_unref (factory);
	gtk_widget_destroy (win);
}

int
main (int argc, char **argv)
{
	const char *test_folder = g_getenv ("TEST_FOLDER");
	if (test_folder && *test_folder) {
		g_setenv ("HOME", test_folder, TRUE);
		g_setenv ("XDG_CONFIG_HOME", test_folder, TRUE);
		g_setenv ("XDG_DATA_HOME", test_folder, TRUE);
	}

	g_test_init (&argc, &argv, NULL);
	gtk_init (&argc, &argv);

	g_test_add_func ("/gal/util/bit-array", test_bit_array);
	g_test_add_func ("/gal/util/sorter-array", test_sorter_array);
	g_test_add_func ("/gal/util/xml-utils", test_xml_utils);
	g_test_add_func ("/gal/util/misc", test_util_misc);
	g_test_add_func ("/gal/util/text-event-processor", test_text_event_processor);
	g_test_add_func ("/gal/widgets/unicode", test_unicode);
	g_test_add_func ("/gal/widgets/categories", test_categories);
	g_test_add_func ("/gal/widgets/popup-and-combo", test_popup_and_combo);
	g_test_add_func ("/gal/widgets/file-selection", test_file_selection);
	g_test_add_func ("/gal/widgets/colors-and-cursors", test_colors_and_cursors);
	g_test_add_func ("/gal/e-table/cell-progress", test_cell_progress);
	g_test_add_func ("/gal/e-table/cell-pixbuf", test_cell_pixbuf);
	g_test_add_func ("/gal/e-table/cell-date", test_cell_date);
	g_test_add_func ("/gal/e-table/without", test_table_without);
	g_test_add_func ("/gal/e-table/table-and-glade", test_table_and_glade);
	g_test_add_func ("/gal/e-table/tree-sorted-and-signals", test_tree_sorted_and_signals);
	g_test_add_func ("/gal/e-text/text-and-signals", test_etext_and_signals);
	g_test_add_func ("/gal/menus/views", test_menus_views);
	g_test_add_func ("/gal/shortcut-bar/model-and-bar", test_shortcut_bar);
	g_test_add_func ("/gal/a11y/registry-and-table", test_a11y_registry_and_table);
	g_test_add_func ("/gal/a11y/etext", test_a11y_etext);

	return g_test_run ();
}
