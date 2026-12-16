/* Tests for capplets, libbackground, libsounds, control-center shell, and typing-break */

#include <config.h>

#include <string.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <glade/glade.h>
#include <gconf/gconf-client.h>
#include <libgnome/libgnome.h>
#include <libgnomeui/libgnomeui.h>
#include <libgnomevfs/gnome-vfs.h>

#include "libbackground/preferences.h"
#include "libsounds/sound-properties.h"
#include "libsounds/sound-view.h"
#include "control-center/gnomecc-rounded-rect.h"
#include "typing-break/drw-monitor.h"

/* Pull in background XML loader directly so we test gnome_wp_xml_load_xml / save_list. */
#include "capplets/background/gnome-wp-capplet.h"

static char *fake_home;
static char *sound_glade_path;
static char *net_glade_path;

static void
test_libbackground_unset_keys (void)
{
	BGPreferences *prefs;
	GConfClient *client = gconf_client_get_default ();

	gconf_client_unset (client, "/desktop/gnome/background/picture_filename", NULL);
	gconf_client_unset (client, "/desktop/gnome/background/picture_options", NULL);
	gconf_client_unset (client, "/desktop/gnome/background/primary_color", NULL);
	gconf_client_unset (client, "/desktop/gnome/background/secondary_color", NULL);
	gconf_client_unset (client, "/desktop/gnome/background/color_shading_type", NULL);

	prefs = BG_PREFERENCES (bg_preferences_new ());
	g_assert_nonnull (prefs);
	bg_preferences_load (prefs);
	g_object_unref (prefs);
	g_object_unref (client);
}

static void
test_background_xml (void)
{
	GnomeWPCapplet capplet = { 0 };
	g_autofree char *gnome2_dir = g_build_filename (fake_home, ".gnome2", NULL);
	g_autofree char *bg_xml = g_build_filename (gnome2_dir, "backgrounds.xml", NULL);
	g_autofree char *img_path = g_build_filename (fake_home, "wp.png", NULL);
	g_autoptr (GError) err = NULL;
	GdkPixbuf *px;
	GnomeWPItem *item;

	g_assert_cmpint (g_mkdir_with_parents (gnome2_dir, 0755), ==, 0);
	px = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 16, 16);
	gdk_pixbuf_fill (px, 0x336699ff);
	g_assert_true (gdk_pixbuf_save (px, img_path, "png", &err, NULL));
	g_assert_no_error (err);
	g_object_unref (px);

	capplet.client = gconf_client_get_default ();
	capplet.wphash = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, (GDestroyNotify) gnome_wp_item_free);
	capplet.model = GTK_TREE_MODEL (gtk_list_store_new (2, GDK_TYPE_PIXBUF, G_TYPE_STRING));
	capplet.thumbs = gnome_thumbnail_factory_new (GNOME_THUMBNAIL_SIZE_NORMAL);

	/* Empty / invalid XML must not crash on NULL wplist or NULL root. */
	g_assert_true (g_file_set_contents (bg_xml, "", -1, &err));
	g_assert_no_error (err);
	gnome_wp_xml_load_list (&capplet);
	g_assert_null (g_hash_table_lookup (capplet.wphash, img_path));

	/* Valid XML with <name> lacking xml:lang (NULL nodelang) and duplicate <name>. */
	{
		g_autofree char *xml = g_strdup_printf (
			"<?xml version=\"1.0\"?>\n"
			"<wallpapers>\n"
			"  <wallpaper deleted=\"false\">\n"
			"    <!-- comment node must be skipped without warning -->\n"
			"    <name>Test Wallpaper</name>\n"
			"    <name>Second Default Name</name>\n"
			"    <name xml:lang=\"fr\">Papier Peint</name>\n"
			"    <filename>%s</filename>\n"
			"    <options>stretched</options>\n"
			"    <shade_type>solid</shade_type>\n"
			"    <pcolor>#112233</pcolor>\n"
			"    <scolor>#445566</scolor>\n"
			"  </wallpaper>\n"
			"</wallpapers>\n",
			img_path);
		g_assert_true (g_file_set_contents (bg_xml, xml, -1, &err));
		g_assert_no_error (err);
	}

	gnome_wp_xml_load_list (&capplet);
	item = g_hash_table_lookup (capplet.wphash, img_path);
	g_assert_nonnull (item);
	g_assert_cmpstr (item->name, ==, "Test Wallpaper");

	/* Thumbnail preview and dimensions must load (previously thumburi missed file://). */
	{
		GdkPixbuf *thumb = gnome_wp_item_get_thumbnail (item, capplet.thumbs);
		g_assert_nonnull (thumb);
		g_object_unref (thumb);
		g_assert_cmpint (item->width, ==, 16);
		g_assert_cmpint (item->height, ==, 16);
		gnome_wp_item_update_description (item);
		g_assert_nonnull (strstr (item->description, "16 pixels x 16 pixels"));
	}

	/* GNOME 2.22+ XML <background> wrapper (Debian desktop-base) with <options>zoom</options>
	 * must resolve to the concrete image file and normalize options to "scaled". */
	{
		g_autofree char *img2_path = g_build_filename (fake_home, "debian-wp.png", NULL);
		g_autofree char *wrapper_xml = g_build_filename (fake_home, "gnome-background.xml", NULL);
		g_autofree char *wrapper_body = NULL;
		g_autofree char *list_xml = NULL;
		GnomeWPItem *xml_item;
		GdkPixbuf *thumb;

		px = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 32, 24);
		gdk_pixbuf_fill (px, 0x228844ff);
		g_assert_true (gdk_pixbuf_save (px, img2_path, "png", &err, NULL));
		g_assert_no_error (err);
		g_object_unref (px);

		wrapper_body = g_strdup_printf (
			"<background>\n"
			"  <static>\n"
			"    <duration>8640000.0</duration>\n"
			"    <file>\n"
			"      <size width=\"1920\" height=\"1080\">%s</size>\n"
			"    </file>\n"
			"  </static>\n"
			"</background>\n",
			img2_path);
		g_assert_true (g_file_set_contents (wrapper_xml, wrapper_body, -1, &err));
		g_assert_no_error (err);

		list_xml = g_strdup_printf (
			"<?xml version=\"1.0\"?>\n"
			"<wallpapers>\n"
			"  <wallpaper deleted=\"false\">\n"
			"    <name>Debian XML Wallpaper</name>\n"
			"    <filename>%s</filename>\n"
			"    <options>zoom</options>\n"
			"    <pcolor>#ffffff</pcolor>\n"
			"    <scolor>#000000</scolor>\n"
			"  </wallpaper>\n"
			"</wallpapers>\n",
			wrapper_xml);
		g_assert_true (g_file_set_contents (bg_xml, list_xml, -1, &err));
		g_assert_no_error (err);

		gnome_wp_xml_load_list (&capplet);
		xml_item = g_hash_table_lookup (capplet.wphash, img2_path);
		g_assert_nonnull (xml_item);
		g_assert_cmpstr (xml_item->name, ==, "Debian XML Wallpaper");
		g_assert_cmpstr (xml_item->options, ==, "scaled");
		thumb = gnome_wp_item_get_thumbnail (xml_item, capplet.thumbs);
		g_assert_nonnull (thumb);
		g_object_unref (thumb);
		g_assert_cmpint (xml_item->width, ==, 32);
		g_assert_cmpint (xml_item->height, ==, 24);
	}

	/* Round-trip save must succeed without leaks. */
	gnome_wp_xml_save_list (&capplet);
	g_assert_true (g_file_test (bg_xml, G_FILE_TEST_EXISTS));

	g_hash_table_destroy (capplet.wphash);
	g_object_unref (capplet.model);
	g_object_unref (capplet.thumbs);
	g_object_unref (capplet.client);
}

static gboolean
close_unexpected_dialog_cb (gpointer data)
{
	gboolean *saw_dialog = data;
	GList *tops = gtk_window_list_toplevels ();

	for (GList *l = tops; l != NULL; l = l->next) {
		if (GTK_IS_MESSAGE_DIALOG (l->data) && GTK_WIDGET_VISIBLE (l->data)) {
			*saw_dialog = TRUE;
			gtk_dialog_response (GTK_DIALOG (l->data), GTK_RESPONSE_CLOSE);
		}
	}
	g_list_free (tops);
	return TRUE;
}

static void
test_sound_view_wav_and_ogg (void)
{
	SoundProperties *props;
	GtkWidget *view;
	GtkWidget *window;
	SoundEvent *ev;
	g_autofree char *soundlist_path = g_build_filename (fake_home, "test.soundlist", NULL);
	g_autofree char *wav_path = g_build_filename (fake_home, "beep.wav", NULL);
	g_autofree char *ogg_path = g_build_filename (fake_home, "beep.ogg", NULL);
	g_autoptr (GError) err = NULL;
	/* Minimal 44-byte RIFF/WAVE header. */
	static const guint8 wav_bytes[44] = {
		'R','I','F','F', 36,0,0,0, 'W','A','V','E',
		'f','m','t',' ', 16,0,0,0, 1,0, 1,0, 0x44,0xac,0,0, 0x88,0x58,1,0, 2,0, 16,0,
		'd','a','t','a', 0,0,0,0
	};
	/* Minimal OggS page header with Vorbis identification magic. */
	static const guint8 ogg_bytes[36] = {
		'O','g','g','S', 0, 2, 0,0,0,0,0,0,0,0, 1,0,0,0, 0,0,0,0, 0,0,0,0, 1, 8,
		1, 'v','o','r','b','i','s', 0
	};
	GList *children;
	GtkWidget *entry_widget = NULL;

	g_assert_true (g_file_set_contents (wav_path, (const char *) wav_bytes, sizeof (wav_bytes), &err));
	g_assert_no_error (err);
	g_assert_true (g_file_set_contents (ogg_path, (const char *) ogg_bytes, sizeof (ogg_bytes), &err));
	g_assert_no_error (err);
	g_assert_true (g_file_set_contents (soundlist_path,
		"[__section_info__]\n"
		"description=Test Sounds\n"
		"\n"
		"[alert]\n"
		"file=\n"
		"description=Test Alert\n", -1, &err));
	g_assert_no_error (err);

	props = sound_properties_new ();
	g_object_ref_sink (props);
	sound_properties_add_file (props, soundlist_path, TRUE, NULL);
	ev = sound_properties_lookup_event (props, "test", "alert");
	g_assert_nonnull (ev);

	window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	view = sound_view_new (props);
	gtk_container_add (GTK_CONTAINER (window), view);
	gtk_widget_show_all (window);

	/* Select the event row so entry_changed_cb validates files against it. */
	children = gtk_container_get_children (GTK_CONTAINER (view));
	for (GList *l = children; l != NULL; l = l->next) {
		if (GTK_IS_SCROLLED_WINDOW (l->data)) {
			GtkWidget *tv = gtk_bin_get_child (GTK_BIN (l->data));
			GtkTreeSelection *sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (tv));
			GtkTreeModel *model = gtk_tree_view_get_model (GTK_TREE_VIEW (tv));
			GtkTreeIter parent, child;
			g_assert_true (gtk_tree_model_get_iter_first (model, &parent));
			g_assert_true (gtk_tree_model_iter_children (model, &child, &parent));
			gtk_tree_selection_select_iter (sel, &child);
		} else if (GTK_IS_HBOX (l->data)) {
			GList *hbox_kids = gtk_container_get_children (GTK_CONTAINER (l->data));
			for (GList *h = hbox_kids; h != NULL; h = h->next) {
				if (GTK_IS_VBOX (h->data)) {
					GList *vk = gtk_container_get_children (GTK_CONTAINER (h->data));
					for (GList *v = vk; v != NULL; v = v->next) {
						if (GNOME_IS_FILE_ENTRY (v->data))
							entry_widget = gnome_file_entry_gtk_entry (GNOME_FILE_ENTRY (v->data));
					}
					g_list_free (vk);
				}
			}
			g_list_free (hbox_kids);
		}
	}
	g_list_free (children);
	g_assert_nonnull (entry_widget);

	/* WAV file is accepted without popping an error dialog. */
	{
		gboolean saw_error_dialog = FALSE;
		guint guard = g_timeout_add (100, close_unexpected_dialog_cb, &saw_error_dialog);

		gtk_entry_set_text (GTK_ENTRY (entry_widget), wav_path);
		g_source_remove (guard);
		g_assert_false (saw_error_dialog);
		g_assert_cmpstr (ev->file, ==, wav_path);
	}

	/* Ogg Vorbis file is also accepted without popping an error dialog. */
	{
		gboolean saw_error_dialog = FALSE;
		guint guard = g_timeout_add (100, close_unexpected_dialog_cb, &saw_error_dialog);

		gtk_entry_set_text (GTK_ENTRY (entry_widget), ogg_path);
		g_source_remove (guard);
		g_assert_false (saw_error_dialog);
		g_assert_cmpstr (ev->file, ==, ogg_path);
	}

	gtk_widget_destroy (window);
	gtk_object_destroy (GTK_OBJECT (props));
	g_object_unref (props);
}

static void
test_rounded_rect_gresource (void)
{
	g_autoptr (GError) err = NULL;
	GdkPixbuf *pixbuf;

	/* Verify the built-in rounded-rect corner texture loads cleanly from GResource. */
	pixbuf = gdk_pixbuf_new_from_resource ("/org/gnome/control-center/text-selection-frame.png", &err);
	g_assert_no_error (err);
	g_assert_nonnull (pixbuf);
	g_assert_cmpint (gdk_pixbuf_get_width (pixbuf), >=, 10);
	g_assert_cmpint (gdk_pixbuf_get_height (pixbuf), >=, 10);
	g_object_unref (pixbuf);
}

static void
test_typing_break_monitor (void)
{
	DrwMonitor *monitor;

	/* Verifies XScreenSaverQueryInfo works cleanly under Xvfb. */
	monitor = drw_monitor_new ();
	g_assert_nonnull (monitor);
	while (g_main_context_pending (NULL))
		g_main_context_iteration (NULL, FALSE);
	g_object_unref (monitor);
}

static void
test_sound_glade_and_net_glade_present (void)
{
	GladeXML *xml;
	GtkWidget *enable_toggle;
	GtkWidget *events_toggle;
	GtkWidget *events_vbox;

	/* Verify sound-properties.glade contains the expected widgets used by the ESounD-free setup. */
	xml = glade_xml_new (sound_glade_path, "prefs_widget", NULL);
	g_assert_nonnull (xml);
	enable_toggle = glade_xml_get_widget (xml, "enable_toggle");
	events_toggle = glade_xml_get_widget (xml, "events_toggle");
	events_vbox = glade_xml_get_widget (xml, "events_vbox");
	g_assert_nonnull (enable_toggle);
	g_assert_nonnull (events_toggle);
	g_assert_nonnull (events_vbox);
	g_object_unref (xml);

	xml = glade_xml_new (net_glade_path, "network_dialog", NULL);
	g_assert_nonnull (xml);
	g_object_unref (xml);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 3);
	g_assert_nonnull (folder);
	sound_glade_path = argv[1];
	net_glade_path = argv[2];

	fake_home = g_build_filename (folder, "home", NULL);
	g_assert_cmpint (g_mkdir_with_parents (fake_home, 0755), ==, 0);
	g_setenv ("HOME", fake_home, TRUE);

	gnome_program_init ("test-capplets", VERSION, LIBGNOMEUI_MODULE, argc, argv,
	                    GNOME_CLIENT_PARAM_SM_CONNECT, FALSE, NULL);
	g_assert_true (gnome_vfs_init ());

	g_test_add_func ("/capplets/libbackground-unset-keys", test_libbackground_unset_keys);
	g_test_add_func ("/capplets/background-xml", test_background_xml);
	g_test_add_func ("/capplets/sound-view-wav-and-ogg", test_sound_view_wav_and_ogg);
	g_test_add_func ("/capplets/rounded-rect-gresource", test_rounded_rect_gresource);
	g_test_add_func ("/capplets/typing-break-monitor", test_typing_break_monitor);
	g_test_add_func ("/capplets/glade-widgets", test_sound_glade_and_net_glade_present);
	status = g_test_run ();

	gnome_vfs_shutdown ();
	g_free (fake_home);
	return status;
}
