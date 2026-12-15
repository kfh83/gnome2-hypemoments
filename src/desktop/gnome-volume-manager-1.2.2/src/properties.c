/*
 * src/properties.c - control panel applet for gnome-volume-manager
 *
 * Robert Love <rml@ximian.com>
 *
 * (C) Copyright 2004 Novell, Inc.
 *
 * Licensed under the GNU GPL v2.  See COPYING.
 */

#include "config.h"

#include <stdlib.h>
#include <gnome.h>
#include <gtk/gtkwindow.h>
#include <glade/glade.h>
#include <gconf/gconf-client.h>

#include "gvm.h"

#ifdef ENABLE_NLS
#  include <libintl.h>
#  define _(String) gettext (String)
#  ifdef gettext_noop
#    define N_(String) gettext_noop (String)
#  else
#    define N_(String) (String)
#  endif
#else
#  define _(String) (String)
#  define N_(String) (String)
#endif

static GtkWidget *dialog;
static GtkWidget *automount_drives_cb;
static GtkWidget *automount_media_cb;
static GtkWidget *autobrowse_cb;
static GtkWidget *autorun_cb;
static GtkWidget *autoplay_cda_cb;
static GtkWidget *command_cda_hbox;
static GtkWidget *command_cda_entry;
static GtkWidget *command_cda_fileentry;
static GtkWidget *autoburn_cdr_cb;
static GtkWidget *command_cdr_fileentry;
static GtkWidget *command_cdr_entry;
static GtkWidget *command_cdr_hbox;
static GtkWidget *autoplay_dvd_cb;
static GtkWidget *command_dvd_hbox;
static GtkWidget *command_dvd_fileentry;
static GtkWidget *command_dvd_entry;
static GtkWidget *autophoto_cb;
static GtkWidget *command_photo_fileentry;
static GtkWidget *command_photo_entry;
static GtkWidget *command_photo_hbox;

static gboolean lock_config = FALSE;

static struct gvm_configuration config;

/*
 * set_sensitivity - set the widget sensitivity based on the configuration
 */
static void
set_sensitivity (void)
{
	gtk_widget_set_sensitive (autorun_cb,
			config.automount_media || config.automount_drives);
	gtk_widget_set_sensitive (command_cda_hbox, config.autoplay_cda);
	gtk_widget_set_sensitive (command_cdr_hbox, config.autoburn_cdr);
	gtk_widget_set_sensitive (command_dvd_hbox, config.autoplay_dvd);
	gtk_widget_set_sensitive (command_photo_hbox, config.autophoto);
}

/*
 * write_config - sync configure structure => gconf keys
 */
static void
write_config (void)
{
	gconf_client_set_bool (config.client, GCONF_ROOT "automount_drives",
			       config.automount_drives, NULL);
	gconf_client_set_bool (config.client, GCONF_ROOT "automount_media",
			       config.automount_media, NULL);
	gconf_client_set_bool (config.client, GCONF_ROOT "autobrowse",
			       config.autobrowse, NULL);
	gconf_client_set_bool (config.client, GCONF_ROOT "autorun",
			       config.autorun, NULL);
	gconf_client_set_bool (config.client, GCONF_ROOT "autoburn_cdr",
			       config.autoburn_cdr, NULL);
	if (config.autoburn_cdr_command != NULL)
		gconf_client_set_string (config.client,
					 GCONF_ROOT "autoburn_cdr_command",
					 config.autoburn_cdr_command, NULL);
	gconf_client_set_bool (config.client, GCONF_ROOT "autoplay_cda",
			       config.autoplay_cda, NULL);
	if (config.autoplay_cda_command != NULL)
		gconf_client_set_string (config.client,
					 GCONF_ROOT "autoplay_cda_command",
					 config.autoplay_cda_command, NULL);
	gconf_client_set_bool (config.client, GCONF_ROOT "autoplay_dvd",
			       config.autoplay_dvd, NULL);
	if (config.autoplay_dvd_command != NULL)
		gconf_client_set_string (config.client,
					 GCONF_ROOT "autoplay_dvd_command",
					 config.autoplay_dvd_command, NULL);
	gconf_client_set_bool (config.client, GCONF_ROOT "autophoto",
			       config.autophoto, NULL);
	if (config.autophoto_command != NULL)
		gconf_client_set_string (config.client,
					 GCONF_ROOT "autophoto_command",
					 config.autophoto_command, NULL);
}

/*
 * signal_response - respond to GTK signal by sync'ing widgets => config struct
 */
static void
signal_response (GtkWidget *widget, gpointer user_data)
{
	config.automount_drives = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (automount_drives_cb));
	config.automount_media = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (automount_media_cb));
	config.autobrowse = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (autobrowse_cb));
	config.autorun = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (autorun_cb));
	config.autoburn_cdr = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (autoburn_cdr_cb));
	config.autoplay_cda = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (autoplay_cda_cb));
	config.autoplay_dvd = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (autoplay_dvd_cb));
	config.autophoto = gtk_toggle_button_get_active
			(GTK_TOGGLE_BUTTON (autophoto_cb));
	g_free (config.autoplay_cda_command);
	config.autoplay_cda_command = gtk_editable_get_chars
		(GTK_EDITABLE (command_cda_entry), 0, -1);
	g_free (config.autoplay_dvd_command);
	config.autoplay_dvd_command = gtk_editable_get_chars
		(GTK_EDITABLE (command_dvd_entry), 0, -1);
	g_free (config.autoburn_cdr_command);
	config.autoburn_cdr_command = gtk_editable_get_chars
		(GTK_EDITABLE (command_cdr_entry), 0, -1);
	g_free (config.autophoto_command);
	config.autophoto_command = gtk_editable_get_chars
		(GTK_EDITABLE (command_photo_entry), 0, -1);

	set_sensitivity ();

	if (lock_config == FALSE)
		write_config ();
}

/*
 * check_clipboard - check if the CLIPBOARD_NAME clipboard is available
 *
 * Returns TRUE if the CLIPBOARD_NAME clipboard is out there and FALSE
 * otherwise
 */
static gboolean
check_clipboard (void)
{
	GdkAtom selection = gdk_atom_intern (CLIPBOARD_NAME, FALSE);
	GtkClipboard *clipboard = gtk_clipboard_get (selection);

	return gtk_clipboard_wait_is_target_available (clipboard, selection);
}

/*
 * check_daemon - check if the daemon itself is running. if not, and if we
 * have configuration options set that would make it worthwhile to run, run
 * it.
 */
static void
check_daemon (void)
{
	char *argv[2];
	GError *error = NULL;

	if (!(config.automount_drives || config.automount_media
			|| config.autobrowse || config.autorun
			|| config.autoburn_cdr || config.autoplay_cda
			|| config.autoplay_dvd || config.autophoto)
			|| check_clipboard ())
		return;

	argv[0] = BINDIR "/gnome-volume-manager";
	argv[1] = NULL;
	g_spawn_async (g_get_home_dir (), argv, NULL, 0, NULL,
			NULL, NULL, &error);

	if (error) {
		GtkWidget *message = gtk_message_dialog_new
			(GTK_WINDOW (dialog), GTK_DIALOG_DESTROY_WITH_PARENT,
			GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
			_("Error starting gnome-volume-manager daemon:\n%s"),
			error->message);

		gtk_dialog_run (GTK_DIALOG (message));
		gtk_widget_destroy (message);

		g_error_free (error);

		exit (EXIT_FAILURE);
	}
}

/*
 * update_widgets - sync configure structure -> widgets
 */
static void
update_widgets (void)
{
	lock_config = TRUE;

	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (automount_drives_cb),
				      config.automount_drives);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (automount_media_cb),
				      config.automount_media);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (autobrowse_cb),
				      config.autobrowse);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (autorun_cb),
				      config.autorun);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (autoplay_cda_cb),
				      config.autoplay_cda);

	if (config.autoplay_cda_command != NULL)
		gtk_entry_set_text (GTK_ENTRY (command_cda_entry),
				    config.autoplay_cda_command);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (autoburn_cdr_cb),
				      config.autoburn_cdr);
	if (config.autoburn_cdr_command != NULL)
		gtk_entry_set_text (GTK_ENTRY (command_cdr_entry),
				    config.autoburn_cdr_command);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (autoplay_dvd_cb),
				      config.autoplay_dvd);
	if (config.autoplay_dvd_command != NULL)
		gtk_entry_set_text (GTK_ENTRY (command_dvd_entry),
				    config.autoplay_dvd_command);
	gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (autophoto_cb),
				      config.autophoto);
	if (config.autophoto_command != NULL)
		gtk_entry_set_text (GTK_ENTRY (command_photo_entry),
				    config.autophoto_command);

	set_sensitivity ();

	check_daemon ();

	lock_config = FALSE;
}

/*
 * read_config - sync gconf keys -> configure structure
 */
static void
read_config (void)
{
	config.automount_drives = gconf_client_get_bool (config.client,
			GCONF_ROOT "automount_drives", NULL);
	config.automount_media = gconf_client_get_bool (config.client,
			GCONF_ROOT "automount_media", NULL);
	config.autobrowse = gconf_client_get_bool (config.client,
			GCONF_ROOT "autobrowse", NULL);
	config.autorun = gconf_client_get_bool (config.client,
			GCONF_ROOT "autorun", NULL);
	config.autoplay_cda = gconf_client_get_bool (config.client,
			GCONF_ROOT "autoplay_cda", NULL);
	g_free (config.autoplay_cda_command);
	config.autoplay_cda_command =
			gconf_client_get_string (config.client,
			GCONF_ROOT "autoplay_cda_command", NULL);
	config.autoburn_cdr =
			gconf_client_get_bool (config.client,
			GCONF_ROOT "autoburn_cdr", NULL);
	g_free (config.autoburn_cdr_command);
	config.autoburn_cdr_command =
			gconf_client_get_string (config.client,
			GCONF_ROOT "autoburn_cdr_command", NULL);
	config.autoplay_dvd = gconf_client_get_bool (config.client,
			GCONF_ROOT "autoplay_dvd", NULL);
	g_free (config.autoplay_dvd_command);
	config.autoplay_dvd_command =
			gconf_client_get_string (config.client,
			GCONF_ROOT "autoplay_dvd_command", NULL);
	config.autophoto = gconf_client_get_bool (config.client,
			GCONF_ROOT "autophoto", NULL);
	g_free (config.autophoto_command);
	config.autophoto_command =
			gconf_client_get_string (config.client,
			GCONF_ROOT "autophoto_command", NULL);

	update_widgets ();
}

/*
 * config_change_cb - gconf call-back in response to gconf key change.  causes
 * us to reread our configuration.
 */
static void
config_change_cb (GConfClient *client,
		  guint id,
		  GConfEntry *entry,
		  gpointer data)
{
	if (entry == NULL || entry->value == NULL)
		return;

	read_config ();
}

/*
 * close_cb - gtk call-back on the "Close" button
 */
static void
close_cb (GtkDialog *dlg, gint response_id, gpointer user_data)
{
	gtk_widget_destroy (dialog);
	gtk_main_quit ();
}

/*
 * set_icon - helper function to bind an icon from a given GnomeIconTheme to
 * a given GtkImage.
 */
static void
set_icon (GtkImage *image, GnomeIconTheme *theme, const char *name)
{
	char *file;

	file = gnome_icon_theme_lookup_icon (theme, name, 48, NULL, NULL);
	if (file) {
		gtk_image_set_from_file (image, file);
		g_free (file);
	}
}

#define GLADE_XML_FILE	"gnome-volume-properties.glade"

/*
 * init_capplet - initialize this little beast.
 */
static void
init_capplet (void)
{
	GnomeIconTheme *icon_theme;
	GtkWidget *icon;
	GladeXML *xml;
	gchar *glade_file;

	config.client = gconf_client_get_default ();
	gconf_client_add_dir (config.client, GCONF_ROOT_SANS_SLASH,
			      GCONF_CLIENT_PRELOAD_ONELEVEL, NULL);
	gconf_client_notify_add (config.client, GCONF_ROOT_SANS_SLASH,
				 config_change_cb, NULL, NULL, NULL);

	glade_file = g_build_filename (GLADEDIR, GLADE_XML_FILE, NULL);
	xml = glade_xml_new (glade_file, NULL, PACKAGE);
	g_free (glade_file);

	if (xml == NULL) {
		dialog = gtk_message_dialog_new (NULL,
						 0, GTK_MESSAGE_ERROR,
						 GTK_BUTTONS_OK,
						 "%s",
						 _("Could not load the main "
						   "interface"));
		gtk_message_dialog_format_secondary_text (
				 GTK_MESSAGE_DIALOG (dialog),
				 "%s",
				 _("Please make sure that the "
				   "volume manager is properly "
				   "installed"));

		gtk_dialog_set_default_response (GTK_DIALOG (dialog),
						 GTK_RESPONSE_OK);
		gtk_dialog_run (GTK_DIALOG (dialog));
		gtk_widget_destroy (dialog);
		exit (EXIT_FAILURE);
	}

	dialog = glade_xml_get_widget (xml, "dialog1");

	icon_theme = gnome_icon_theme_new ();

	icon = glade_xml_get_widget (xml, "removable_drives_image");
	set_icon (GTK_IMAGE (icon), icon_theme, "gnome-dev-removable");
	icon = glade_xml_get_widget (xml, "audio_cd_image");
	set_icon (GTK_IMAGE (icon), icon_theme, "gnome-dev-cdrom-audio");
	icon = glade_xml_get_widget (xml, "blank_cd_image");
	set_icon (GTK_IMAGE (icon), icon_theme, "gnome-dev-disc-cdr");
	icon = glade_xml_get_widget (xml, "dvd_video_image");
	set_icon (GTK_IMAGE (icon), icon_theme, "gnome-dev-dvd");
	icon = glade_xml_get_widget (xml, "digital_camera_image");
	set_icon (GTK_IMAGE (icon), icon_theme, "applets-screenshooter");

	gtk_window_set_default_icon_name ("gnome-dev-cdrom");

	g_object_unref (icon_theme);

	automount_drives_cb = glade_xml_get_widget (xml, "automount_drives_cb");
	automount_media_cb = glade_xml_get_widget (xml, "automount_media_cb");
	autobrowse_cb = glade_xml_get_widget (xml, "autobrowse_cb");
	autorun_cb = glade_xml_get_widget (xml, "autorun_cb");

	autoplay_cda_cb = glade_xml_get_widget (xml, "autoplay_cda_cb");
	command_cda_entry = glade_xml_get_widget (xml, "command_cda_entry");
	command_cda_fileentry = gnome_file_entry_gnome_entry (GNOME_FILE_ENTRY
			(glade_xml_get_widget (xml, "command_cda_fileentry")));
	command_cda_hbox = glade_xml_get_widget (xml, "command_cda_hbox");

	gnome_entry_set_history_id (GNOME_ENTRY (command_cda_fileentry),
				    "CD_CAPPLET_ID");
	gtk_combo_set_case_sensitive (GTK_COMBO (command_cda_fileentry),
				      FALSE);

	autoplay_dvd_cb = glade_xml_get_widget (xml, "autoplay_dvd_cb");
	command_dvd_entry = glade_xml_get_widget (xml, "command_dvd_entry");
	command_dvd_fileentry = gnome_file_entry_gnome_entry (GNOME_FILE_ENTRY
			(glade_xml_get_widget (xml, "command_dvd_fileentry")));
	command_dvd_hbox = glade_xml_get_widget (xml, "command_dvd_hbox");
	gnome_entry_set_history_id (GNOME_ENTRY (command_dvd_fileentry),
			"CD_CAPPLET_ID");
	gtk_combo_set_case_sensitive (GTK_COMBO (command_dvd_fileentry),
				      FALSE);

	autoburn_cdr_cb = glade_xml_get_widget (xml, "autoburn_cdr_cb");
	command_cdr_entry = glade_xml_get_widget (xml, "command_cdr_entry");
	command_cdr_fileentry = gnome_file_entry_gnome_entry (GNOME_FILE_ENTRY
			(glade_xml_get_widget (xml, "command_cdr_fileentry")));
	command_cdr_hbox = glade_xml_get_widget (xml, "command_cdr_hbox");
	gnome_entry_set_history_id (GNOME_ENTRY (command_cdr_fileentry),
			"CD_CAPPLET_ID");
	gtk_combo_set_case_sensitive (GTK_COMBO (command_cdr_fileentry),
			FALSE);
	autophoto_cb = glade_xml_get_widget (xml, "autophoto_cb");
	command_photo_entry = glade_xml_get_widget (xml, "command_photo_entry");
	command_photo_fileentry = gnome_file_entry_gnome_entry
			(GNOME_FILE_ENTRY (glade_xml_get_widget (xml,
			"command_photo_fileentry")));
	command_photo_hbox = glade_xml_get_widget (xml, "command_photo_hbox");
	gnome_entry_set_history_id (GNOME_ENTRY (command_photo_fileentry),
			"CD_CAPPLET_ID");
	gtk_combo_set_case_sensitive (GTK_COMBO (command_photo_fileentry),
			FALSE);

	g_object_unref (xml);

	read_config ();

	g_signal_connect (automount_drives_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);
	g_signal_connect (automount_media_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);
	g_signal_connect (autobrowse_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);
	g_signal_connect (autorun_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);

	g_signal_connect (autoplay_cda_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);
	g_signal_connect (command_cda_entry, "changed",
			  G_CALLBACK (signal_response), NULL);

	g_signal_connect (autoburn_cdr_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);
	g_signal_connect (command_cdr_entry, "changed",
			  G_CALLBACK (signal_response), NULL);

	g_signal_connect (autoplay_dvd_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);
	g_signal_connect (command_dvd_entry, "changed",
			  G_CALLBACK (signal_response), NULL);

	g_signal_connect (autophoto_cb, "toggled",
			  G_CALLBACK (signal_response), NULL);
	g_signal_connect (command_photo_entry, "changed",
			  G_CALLBACK (signal_response), NULL);

	gtk_widget_show_all (dialog);
	g_signal_connect (dialog, "response",
			  G_CALLBACK (close_cb), NULL);

	check_daemon ();
}

int
main (int argc, char *argv[])
{
	gnome_program_init (PACKAGE, VERSION, LIBGNOMEUI_MODULE, argc, argv,
			    GNOME_PARAM_NONE);

	glade_gnome_init ();

	bindtextdomain (PACKAGE, GNOMELOCALEDIR);
	bind_textdomain_codeset (PACKAGE, "UTF-8");
	textdomain (PACKAGE);

	init_capplet ();

	gtk_main ();

	g_free (config.autoplay_cda_command);
	g_free (config.autoburn_cdr_command);
	g_free (config.autoplay_dvd_command);
	g_free (config.autophoto_command);
	if (config.client != NULL)
		g_object_unref (config.client);

	return 0;
}
