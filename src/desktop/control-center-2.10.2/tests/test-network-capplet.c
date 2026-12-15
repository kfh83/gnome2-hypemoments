/* Test for gnome-network-preferences cb_add_url() return value of g_slist_append() */

#include <config.h>
#include <glib/gstdio.h>

int network_capplet_orig_main (int argc, char **argv);
#define main network_capplet_orig_main
#include "../capplets/network/gnome-network-preferences.c"
#undef main

static void
test_add_first_ignore_host (void)
{
	GladeXML *dialog;
	GConfClient *client = gconf_client_get_default ();
	GtkWidget *entry;
	GtkWidget *add_btn;
	GSList *stored;

	gconf_client_add_dir (client, "/system/http_proxy", GCONF_CLIENT_PRELOAD_ONELEVEL, NULL);
	gconf_client_set_list (client, IGNORE_HOSTS_KEY, GCONF_VALUE_STRING, NULL, NULL);

	dialog = glade_xml_new (g_getenv ("TEST_NET_GLADE"), "network_dialog", NULL);
	g_assert_nonnull (dialog);

	setup_dialog (dialog);
	g_assert_null (ignore_hosts);

	/* Adding the very first host when ignore_hosts == NULL previously discarded the
	 * return value of g_slist_append(), leaving ignore_hosts == NULL and saving an empty list! */
	entry = glade_xml_get_widget (dialog, "entry_url");
	add_btn = glade_xml_get_widget (dialog, "button_add_url");
	g_assert_nonnull (entry);
	g_assert_nonnull (add_btn);

	gtk_entry_set_text (GTK_ENTRY (entry), "internal.example");
	gtk_button_clicked (GTK_BUTTON (add_btn));

	g_assert_nonnull (ignore_hosts);
	g_assert_cmpuint (g_slist_length (ignore_hosts), ==, 1);
	g_assert_cmpstr (ignore_hosts->data, ==, "internal.example");

	stored = gconf_client_get_list (client, IGNORE_HOSTS_KEY, GCONF_VALUE_STRING, NULL);
	g_assert_cmpuint (g_slist_length (stored), ==, 1);
	g_assert_cmpstr (stored->data, ==, "internal.example");
	g_slist_free_full (stored, g_free);

	gtk_widget_destroy (glade_xml_get_widget (dialog, "network_dialog"));
	g_object_unref (dialog);
	g_slist_free_full (ignore_hosts, g_free);
	ignore_hosts = NULL;
	g_object_unref (client);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 2);
	g_assert_nonnull (folder);
	g_setenv ("HOME", folder, TRUE);
	g_setenv ("TEST_NET_GLADE", argv[1], TRUE);

	gnome_program_init ("test-network-capplet", VERSION, LIBGNOMEUI_MODULE, argc, argv,
	                    GNOME_CLIENT_PARAM_SM_CONNECT, FALSE, NULL);

	g_test_add_func ("/network-capplet/add-first-ignore-host", test_add_first_ignore_host);
	status = g_test_run ();
	return status;
}
