/*
 * src/manager.c - GNOME Volume Manager
 *
 * Robert Love <rml@novell.com>
 *
 * gnome-volume-manager is a simple policy engine that implements a state
 * machine in response to volume and mount events from GIO GVolumeMonitor.
 * Responding to these events, gnome-volume-manager implements automount,
 * autorun, autoplay, automatic photo management, and so on.
 *
 * Licensed under the GNU GPL v2.  See COPYING.
 *
 * (C) Copyright 2005 Novell, Inc.
 */

#include "config.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <gnome.h>
#include <gio/gio.h>
#include <gconf/gconf-client.h>
#include <gdk/gdkx.h>

#include "gvm.h"

#ifdef ENABLE_NLS
# include <libintl.h>
# define _(String) gettext (String)
# ifdef gettext_noop
#   define N_(String) gettext_noop (String)
# else
#   define N_(String) (String)
# endif
#else
# define _(String) (String)
# define N_(String) (String)
#endif

#define GVM_DEBUG
#ifdef GVM_DEBUG
# define dbg(fmt, ...) fprintf (stderr, "%s/%d: " fmt, __FILE__, __LINE__, ##__VA_ARGS__)
#else
# define dbg(fmt, ...) do { } while (0)
#endif

#define warn(fmt, ...) g_warning ("%s/%d: " fmt, __FILE__, __LINE__, ##__VA_ARGS__)

#define NAUTILUS_COMMAND	BINDIR "/nautilus -n --no-desktop %m"

static struct gvm_configuration config;
static GVolumeMonitor *volume_monitor = NULL;

/* List of GVolume* mounted during mount_all () at startup (skip interactive policy) */
static GList *startup_mount_volumes = NULL;

/* List of GMount* seen mounted during the lifetime of the program */
static GList *all_mounted_volumes = NULL;

static int unmount_pending = 0;

static void
gvm_free_config_strings (void)
{
	g_clear_pointer (&config.autoplay_cda_command, g_free);
	g_clear_pointer (&config.autorun_path, g_free);
	g_clear_pointer (&config.autoplay_dvd_command, g_free);
	g_clear_pointer (&config.autoburn_cdr_command, g_free);
	g_clear_pointer (&config.autophoto_command, g_free);
	g_clear_pointer (&config.eject_command, g_free);
}

/*
 * gvm_load_config - synchronize gconf => config structure
 */
static void
gvm_load_config (void)
{
	gvm_free_config_strings ();

	config.automount_drives = gconf_client_get_bool (config.client,
			GCONF_ROOT "automount_drives", NULL);
	config.automount_media = gconf_client_get_bool (config.client,
			GCONF_ROOT "automount_media", NULL);
	config.autoplay_cda = gconf_client_get_bool (config.client,
			GCONF_ROOT "autoplay_cda", NULL);
	config.autobrowse = gconf_client_get_bool (config.client,
			GCONF_ROOT "autobrowse", NULL);
	config.autorun = gconf_client_get_bool (config.client,
			GCONF_ROOT "autorun", NULL);
	config.autophoto = gconf_client_get_bool (config.client,
			GCONF_ROOT "autophoto", NULL);
	config.autoplay_dvd = gconf_client_get_bool (config.client,
			GCONF_ROOT "autoplay_dvd", NULL);
	config.autoplay_cda_command = gconf_client_get_string (config.client,
			GCONF_ROOT "autoplay_cda_command", NULL);
	config.autorun_path = gconf_client_get_string (config.client,
			GCONF_ROOT "autorun_path", NULL);
	config.autoplay_dvd_command = gconf_client_get_string (config.client,
			GCONF_ROOT "autoplay_dvd_command", NULL);
	config.autoburn_cdr = gconf_client_get_bool (config.client,
			GCONF_ROOT "autoburn_cdr", NULL);
	config.autoburn_cdr_command = gconf_client_get_string (config.client,
			GCONF_ROOT "autoburn_cdr_command", NULL);
	config.autophoto_command = gconf_client_get_string (config.client,
			GCONF_ROOT "autophoto_command", NULL);
	config.eject_command = gconf_client_get_string (config.client,
			GCONF_ROOT "eject_command", NULL);

	/*
	 * If all of the options that control our policy are disabled, then we
	 * have no point in living.  Save the user some memory and exit.
	 */
	if (!(config.automount_drives || config.automount_media
			|| config.autobrowse || config.autorun
			|| config.autoburn_cdr || config.autoplay_cda
			|| config.autoplay_dvd || config.autophoto)) {
		dbg ("daemon exit: no point living\n");
		exit (EXIT_SUCCESS);
	}
}

/*
 * gvm_config_changed - gconf_client_notify_add () callback to reload config
 */
static void
gvm_config_changed (GConfClient *client,
		    guint id,
		    GConfEntry *entry,
		    gpointer data)
{
	if (entry == NULL || entry->value == NULL)
		return;

	gvm_load_config ();
}

/*
 * gvm_init_config - initialize gconf client and load config data
 */
static void
gvm_init_config (void)
{
	config.client = gconf_client_get_default ();

	gconf_client_add_dir (config.client, GCONF_ROOT_SANS_SLASH,
			      GCONF_CLIENT_PRELOAD_ONELEVEL, NULL);

	gvm_load_config ();

	gconf_client_notify_add (config.client, GCONF_ROOT_SANS_SLASH,
				 gvm_config_changed, NULL, NULL, NULL);
}

/*
 * gvm_run_command - run the given command, replacing %d with the device node,
 * %h with the device identifier and %m with the given path. Bails out if the
 * command requires a given %d, %h or %m and this is NULL.
 */
static void
gvm_run_command (const char *device, const char *command,
		 const char *path, const char *udi)
{
	char *argv[4];
	gchar *new_command;
	GError *error = NULL;
	GString *exec;
	char *p, *q;

	if (command == NULL || command[0] == '\0')
		return;

	exec = g_string_new (NULL);

	/* perform s/%d/device/, s/%m/path/ and s/%h/udi/ */
	new_command = g_strdup (command);
	q = new_command;
	p = new_command;
	while ((p = strchr (p, '%')) != NULL) {
		if (*(p + 1) == 'd') {
			if (device == NULL)
				goto error;
			*p = '\0';
			g_string_append (exec, q);
			g_string_append (exec, device);
			q = p + 2;
			p = p + 2;
		} else if (*(p + 1) == 'm') {
			gboolean already_quoted;

			if (path == NULL)
				goto error;
			already_quoted = (p > new_command &&
					  (*(p - 1) == '"' || *(p - 1) == '\''));
			*p = '\0';
			g_string_append (exec, q);
			if (already_quoted) {
				g_string_append (exec, path);
			} else {
				char *quoted = g_shell_quote (path);
				g_string_append (exec, quoted);
				g_free (quoted);
			}
			q = p + 2;
			p = p + 2;
		} else if (*(p + 1) == 'h') {
			if (udi == NULL)
				goto error;
			*p = '\0';
			g_string_append (exec, q);
			g_string_append (exec, "\"");
			g_string_append (exec, udi);
			g_string_append (exec, "\"");
			q = p + 2;
			p = p + 2;
		} else {
			p++;
		}
	}
	g_string_append (exec, q);

	argv[0] = "/bin/sh";
	argv[1] = "-c";
	argv[2] = exec->str;
	argv[3] = NULL;

	if (!g_spawn_async (g_get_home_dir (), argv, NULL, 0, NULL, NULL,
			    NULL, &error)) {
		warn ("failed to exec %s: %s\n", exec->str,
		      error ? error->message : "unknown error");
		g_clear_error (&error);
	}

	g_string_free (exec, TRUE);
	g_free (new_command);
	return;

error:
	warn ("command '%s' required unavailable parameter; "
	      "%%d='%s' %%m='%s' %%h='%s'\n",
	      command,
	      device ? device : "(null)",
	      path ? path : "(null)",
	      udi ? udi : "(null)");
	g_string_free (exec, TRUE);
	g_free (new_command);
}

/*
 * gvm_ask_autorun - ask the user if they want to autorun a specific file
 *
 * Returns TRUE if the user selected 'Run' and FALSE otherwise
 */
static gboolean
gvm_ask_autorun (const char *path)
{
	GtkWidget *askme;
	gboolean retval;

	askme = gtk_message_dialog_new (NULL,
					0, GTK_MESSAGE_WARNING,
					GTK_BUTTONS_NONE,
					"%s",
					_("Run command from inserted media?"));
	gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (askme),
						  _("The file \"%s\" on "
						    "the inserted media is an "
						    "auto-run file."),
						  path);
	gtk_dialog_add_buttons (GTK_DIALOG (askme),
				GTK_STOCK_CANCEL, GTK_RESPONSE_REJECT,
				_("_Run Command"), GTK_RESPONSE_ACCEPT,
				NULL);
	gtk_dialog_set_default_response (GTK_DIALOG (askme),
					 GTK_RESPONSE_ACCEPT);

	switch (gtk_dialog_run (GTK_DIALOG (askme))) {
	case GTK_RESPONSE_ACCEPT:
		retval = TRUE;
		break;
	case GTK_RESPONSE_REJECT:
	default:
		retval = FALSE;
		break;
	}

	gtk_widget_destroy (askme);

	return retval;
}

/*
 * gvm_has_dvd_dir - check whether mount_point contains a VIDEO_TS directory
 */
static gboolean
gvm_has_dvd_dir (const char *mount_point)
{
	char *path;
	gboolean retval;

	if (mount_point == NULL)
		return FALSE;

	path = g_build_path (G_DIR_SEPARATOR_S, mount_point, "video_ts", NULL);
	retval = g_file_test (path, G_FILE_TEST_IS_DIR);
	g_free (path);

	if (!retval) {
		path = g_build_path (G_DIR_SEPARATOR_S, mount_point,
				     "VIDEO_TS", NULL);
		retval = g_file_test (path, G_FILE_TEST_IS_DIR);
		g_free (path);
	}

	return retval;
}

/*
 * gvm_find_dcim_dir - return the DCIM/dcim directory path if present, else NULL
 */
static char *
gvm_find_dcim_dir (const char *mount_point)
{
	char *dcim_path;

	if (mount_point == NULL)
		return NULL;

	dcim_path = g_build_path (G_DIR_SEPARATOR_S, mount_point, "DCIM", NULL);
	if (g_file_test (dcim_path, G_FILE_TEST_IS_DIR))
		return dcim_path;
	g_free (dcim_path);

	dcim_path = g_build_path (G_DIR_SEPARATOR_S, mount_point, "dcim", NULL);
	if (g_file_test (dcim_path, G_FILE_TEST_IS_DIR))
		return dcim_path;
	g_free (dcim_path);

	return NULL;
}

/*
 * gvm_prompt_photos - ask the user if they want to import photos and run
 * autophoto_command if accepted.
 */
static void
gvm_prompt_photos (const char *device, const char *path,
		   const char *udi, gboolean is_camera)
{
	enum { IMPORT = 1 };
	GtkWidget *askme;
	gint action;

	if (!config.autophoto)
		return;

	if (is_camera) {
		askme = gtk_message_dialog_new (NULL, 0, GTK_MESSAGE_WARNING,
						GTK_BUTTONS_NONE,
						"%s",
						_("Import photos from camera?"));
		gtk_message_dialog_format_secondary_text (
				GTK_MESSAGE_DIALOG (askme),
				"%s",
				_("There are photos on the plugged-in camera. "
				  "Would you like to import these photos "
				  "into your photo album?"));
	} else {
		askme = gtk_message_dialog_new (NULL, 0, GTK_MESSAGE_WARNING,
						GTK_BUTTONS_NONE,
						"%s",
						_("Import photos from device?"));
		gtk_message_dialog_format_secondary_text (
				GTK_MESSAGE_DIALOG (askme),
				"%s",
				_("There are photos on the inserted media. "
				  "Would you like to import these photos into "
				  "your photo album?"));
	}

	gtk_dialog_add_buttons (GTK_DIALOG (askme),
				GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
				_("_Import Photos"), IMPORT,
				NULL);
	action = gtk_dialog_run (GTK_DIALOG (askme));
	gtk_widget_destroy (askme);

	if (action == IMPORT)
		gvm_run_command (device, config.autophoto_command, path, udi);
}

/*
 * gvm_run_cdplayer - if so configured, execute the user-specified CD player
 */
static void
gvm_run_cdplayer (const char *device, const char *mount_point, const char *udi)
{
	if (config.autoplay_cda)
		gvm_run_command (device, config.autoplay_cda_command,
				 mount_point, udi);
}

/*
 * gvm_run_cdburner - execute the user-specified CD burner command, if configured
 */
static void
gvm_run_cdburner (const char *device, const char *mount_point, const char *udi)
{
	if (config.autoburn_cdr)
		gvm_run_command (device, config.autoburn_cdr_command,
				 mount_point, udi);
}

/*
 * gvm_ask_mixed_mount - for a mixed-mode CD that has both audio tracks and
 * a mounted data filesystem, ask whether to browse files or play tracks.
 *
 * Returns TRUE if the user chose to browse files, FALSE otherwise.
 */
static gboolean
gvm_ask_mixed_mount (const char *device, const char *mount_point, const char *udi)
{
	enum { BROWSE = 1, PLAY = 2 };
	gint action = GTK_RESPONSE_CANCEL;

	if ((config.autobrowse || config.autorun) && config.autoplay_cda) {
		GtkWidget *askme;

		askme = gtk_message_dialog_new (
				NULL, 0,
				GTK_MESSAGE_WARNING,
				GTK_BUTTONS_NONE,
				"%s",
				_("Browse files or play tracks from disc?"));

		gtk_message_dialog_format_secondary_text (
				GTK_MESSAGE_DIALOG (askme),
				"%s",
				_("There are both audio tracks and "
				  "data files on the inserted disc. "
				  "Choose if you want to play the audio "
				  "tracks to listen to music or browse the "
				  "files to manage the stored data."));
		gtk_dialog_add_buttons (GTK_DIALOG (askme),
					_("_Browse Files"), BROWSE,
					GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
					_("_Play Tracks"), PLAY,
					NULL);
		action = gtk_dialog_run (GTK_DIALOG (askme));
		gtk_widget_destroy (askme);
	} else if (config.autoplay_cda) {
		action = PLAY;
	} else if (config.autobrowse || config.autorun) {
		action = BROWSE;
	}

	if (action == PLAY) {
		gvm_run_cdplayer (device, mount_point, udi);
		return FALSE;
	}

	return (action == BROWSE);
}

/*
 * gvm_run_autorun_and_browse - run autorun scripts or launch Nautilus on a
 * mounted local filesystem.
 */
static void
gvm_run_autorun_and_browse (const char *device, const char *mount_point,
			    const char *udi)
{
	gboolean autorun_succeeded = FALSE;

	if (mount_point == NULL)
		return;

	if (config.autorun && config.autorun_path != NULL) {
		char **autorun_fns;
		int i;

		autorun_fns = g_strsplit (config.autorun_path, ":", -1);

		for (i = 0; autorun_fns[i] != NULL; i++) {
			char *path, *argv[2];

			if (autorun_fns[i][0] == '\0')
				continue;

			path = g_build_filename (mount_point,
						 autorun_fns[i], NULL);
			argv[0] = path;
			argv[1] = NULL;

			if (access (path, X_OK) != 0) {
				g_free (path);
				continue;
			}

			if (gvm_ask_autorun (path)) {
				GError *error = NULL;

				if (!g_spawn_async (g_get_home_dir (), argv,
						    NULL, 0, NULL, NULL,
						    NULL, &error)) {
					warn ("failed to exec %s: %s\n", path,
					      error ? error->message : "unknown error");
					g_clear_error (&error);
				} else {
					autorun_succeeded = TRUE;
				}

				g_free (path);
				break;
			}

			g_free (path);
		}

		g_strfreev (autorun_fns);
	}

	if (config.autobrowse && !autorun_succeeded)
		gvm_run_command (device, NAUTILUS_COMMAND, mount_point, udi);
}

/*
 * gvm_volume_get_device - best-effort lookup of Unix device path for a volume
 */
static char *
gvm_volume_get_device (GVolume *volume)
{
	char *device;
	GDrive *drive;

	if (volume == NULL)
		return NULL;

	device = g_volume_get_identifier (volume,
					  G_VOLUME_IDENTIFIER_KIND_UNIX_DEVICE);
	if (device != NULL)
		return device;

	drive = g_volume_get_drive (volume);
	if (drive != NULL) {
		device = g_drive_get_identifier (drive,
						 G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE);
		g_object_unref (drive);
	}

	return device;
}

/*
 * gvm_should_automount_volume - determine if a GVolume should be automounted
 * under the current configuration.
 */
static gboolean
gvm_should_automount_volume (GVolume *volume)
{
	GDrive *drive;
	gboolean should_mount = FALSE;

	if (!g_volume_can_mount (volume) || !g_volume_should_automount (volume))
		return FALSE;

	drive = g_volume_get_drive (volume);
	if (drive != NULL) {
		if (g_drive_is_media_removable (drive))
			should_mount = config.automount_media;
		else if (g_drive_is_removable (drive))
			should_mount = config.automount_drives;
		else
			should_mount = config.automount_drives || config.automount_media;
		g_object_unref (drive);
	} else {
		should_mount = config.automount_drives || config.automount_media;
	}

	return should_mount;
}

/*
 * gvm_volume_mount_cb - async callback for g_volume_mount ()
 */
static void
gvm_volume_mount_cb (GObject *source_object,
		     GAsyncResult *res,
		     gpointer user_data)
{
	GVolume *volume = G_VOLUME (source_object);
	GError *error = NULL;

	if (!g_volume_mount_finish (volume, res, &error)) {
		GList *link;

		if (error != NULL &&
		    !g_error_matches (error, G_IO_ERROR, G_IO_ERROR_ALREADY_MOUNTED)) {
			char *name = g_volume_get_name (volume);
			warn ("failed to mount volume '%s': %s\n",
			      name ? name : "(unknown)", error->message);
			g_free (name);
		}
		g_clear_error (&error);

		link = g_list_find (startup_mount_volumes, volume);
		if (link != NULL) {
			g_object_unref (link->data);
			startup_mount_volumes = g_list_delete_link (
					startup_mount_volumes, link);
		}
	}
}

/*
 * gvm_on_volume_added - GIO GVolumeMonitor::volume-added handler
 */
static void
gvm_on_volume_added (GVolumeMonitor *monitor,
		     GVolume *volume,
		     gpointer user_data)
{
	GMount *mount;
	GFile *activation_root;
	char *name;

	name = g_volume_get_name (volume);
	dbg ("Volume added: %s\n", name ? name : "(unknown)");
	g_free (name);

	mount = g_volume_get_mount (volume);
	if (mount != NULL) {
		g_object_unref (mount);
		return;
	}

	activation_root = g_volume_get_activation_root (volume);
	if (activation_root != NULL && !g_volume_can_mount (volume)) {
		char *uri = g_file_get_uri (activation_root);
		char *device = gvm_volume_get_device (volume);
		char *udi = g_volume_get_identifier (volume,
						     G_VOLUME_IDENTIFIER_KIND_UUID);
		const char *id = udi ? udi : (device ? device : uri);

		if (g_file_has_uri_scheme (activation_root, "burn")) {
			gvm_run_cdburner (device, uri, id);
		} else if (g_file_has_uri_scheme (activation_root, "cdda")) {
			gvm_run_cdplayer (device, uri, id);
		}

		g_free (udi);
		g_free (device);
		g_free (uri);
		g_object_unref (activation_root);
		return;
	}
	if (activation_root != NULL)
		g_object_unref (activation_root);

	if (gvm_should_automount_volume (volume)) {
		dbg ("Automounting volume\n");
		g_volume_mount (volume, G_MOUNT_MOUNT_NONE, NULL, NULL,
				gvm_volume_mount_cb, NULL);
	}
}

/*
 * gvm_on_mount_added - GIO GVolumeMonitor::mount-added handler
 *
 * Inspects mount root path and content types and enforces configured policy.
 */
static void
gvm_on_mount_added (GVolumeMonitor *monitor,
		    GMount *mount,
		    gpointer user_data)
{
	GVolume *volume = NULL;
	GDrive *drive = NULL;
	GFile *root = NULL;
	char *mount_point = NULL;
	char *root_uri = NULL;
	char *device = NULL;
	char *udi = NULL;
	char *dcim_path = NULL;
	char **content_types = NULL;
	gboolean is_blank = FALSE;
	gboolean has_audio = FALSE;
	gboolean is_dvd = FALSE;
	gboolean has_photos = FALSE;
	gboolean is_camera = FALSE;

	if (g_mount_is_shadowed (mount))
		return;

	if (g_list_find (all_mounted_volumes, mount) == NULL)
		all_mounted_volumes = g_list_prepend (all_mounted_volumes,
						      g_object_ref (mount));

	volume = g_mount_get_volume (mount);
	if (volume != NULL) {
		GList *link = g_list_find (startup_mount_volumes, volume);
		if (link != NULL) {
			g_object_unref (link->data);
			startup_mount_volumes = g_list_delete_link (
					startup_mount_volumes, link);
			g_object_unref (volume);
			return;
		}
	}

	root = g_mount_get_root (mount);
	if (root == NULL)
		goto out;

	mount_point = g_file_get_path (root);
	root_uri = g_file_get_uri (root);

	dbg ("Mounted: %s\n", mount_point ? mount_point :
	     (root_uri ? root_uri : "(unknown)"));

	if (volume != NULL) {
		device = gvm_volume_get_device (volume);
		udi = g_volume_get_identifier (volume,
					       G_VOLUME_IDENTIFIER_KIND_UUID);
	}
	if (device == NULL) {
		drive = g_mount_get_drive (mount);
		if (drive != NULL) {
			device = g_drive_get_identifier (
					drive,
					G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE);
			g_object_unref (drive);
		}
	}
	if (udi == NULL)
		udi = g_strdup (device ? device : root_uri);

	content_types = g_mount_guess_content_type_sync (mount, FALSE,
							 NULL, NULL);
	if (content_types != NULL) {
		int i;
		for (i = 0; content_types[i] != NULL; i++) {
			const char *ct = content_types[i];

			if (g_str_has_prefix (ct, "x-content/blank-"))
				is_blank = TRUE;
			else if (strcmp (ct, "x-content/audio-cdda") == 0)
				has_audio = TRUE;
			else if (strcmp (ct, "x-content/video-dvd") == 0)
				is_dvd = TRUE;
			else if (strcmp (ct, "x-content/image-dcf") == 0 ||
				 strcmp (ct, "x-content/image-picturecd") == 0)
				has_photos = TRUE;
		}
		g_strfreev (content_types);
	}

	if (g_file_has_uri_scheme (root, "burn"))
		is_blank = TRUE;
	if (g_file_has_uri_scheme (root, "cdda"))
		has_audio = TRUE;
	if (g_file_has_uri_scheme (root, "gphoto2"))
		is_camera = TRUE;

	if (!is_dvd && gvm_has_dvd_dir (mount_point))
		is_dvd = TRUE;

	dcim_path = gvm_find_dcim_dir (mount_point);
	if (dcim_path != NULL)
		has_photos = TRUE;

	if (is_blank) {
		gvm_run_cdburner (device,
				  mount_point ? mount_point : root_uri,
				  udi);
		goto out;
	}

	if (has_audio) {
		if (mount_point != NULL) {
			if (!gvm_ask_mixed_mount (device, mount_point, udi))
				goto out;
		} else {
			gvm_run_cdplayer (device,
					  root_uri ? root_uri : device,
					  udi);
			goto out;
		}
	}

	if (is_dvd) {
		if (config.autoplay_dvd)
			gvm_run_command (device, config.autoplay_dvd_command,
					 mount_point ? mount_point : root_uri,
					 udi);
		goto out;
	}

	if (is_camera || has_photos) {
		const char *photo_path = dcim_path ? dcim_path :
				(mount_point ? mount_point : root_uri);

		dbg ("Photos/camera detected: %s\n",
		     photo_path ? photo_path : "(unknown)");
		gvm_prompt_photos (device, photo_path, udi,
				   is_camera && dcim_path == NULL);
		goto out;
	}

	gvm_run_autorun_and_browse (device, mount_point, udi);

out:
	g_free (dcim_path);
	g_free (udi);
	g_free (device);
	g_free (root_uri);
	g_free (mount_point);
	if (root != NULL)
		g_object_unref (root);
	if (volume != NULL)
		g_object_unref (volume);
}

/*
 * gvm_on_mount_removed - GIO GVolumeMonitor::mount-removed handler
 */
static void
gvm_on_mount_removed (GVolumeMonitor *monitor,
		      GMount *mount,
		      gpointer user_data)
{
	GList *link;
	char *name = g_mount_get_name (mount);

	dbg ("Unmounted: %s\n", name ? name : "(unknown)");
	g_free (name);

	link = g_list_find (all_mounted_volumes, mount);
	if (link != NULL) {
		g_object_unref (link->data);
		all_mounted_volumes = g_list_delete_link (all_mounted_volumes,
							  link);
	}
}

/*
 * gvm_on_drive_connected - GIO GVolumeMonitor::drive-connected handler
 */
static void
gvm_on_drive_connected (GVolumeMonitor *monitor,
			GDrive *drive,
			gpointer user_data)
{
	char *name = g_drive_get_name (drive);
	char *device = g_drive_get_identifier (
			drive, G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE);

	dbg ("Drive connected: %s (%s)\n",
	     name ? name : "(unknown)",
	     device ? device : "no device");

	g_free (device);
	g_free (name);
}

/*
 * gvm_on_drive_eject_button - GIO GVolumeMonitor::drive-eject-button handler
 */
static void
gvm_on_drive_eject_button (GVolumeMonitor *monitor,
			   GDrive *drive,
			   gpointer user_data)
{
	char *device = g_drive_get_identifier (
			drive, G_DRIVE_IDENTIFIER_KIND_UNIX_DEVICE);

	if (config.eject_command != NULL && config.eject_command[0] != '\0') {
		if (strstr (config.eject_command, "%d") != NULL) {
			gvm_run_command (device, config.eject_command,
					 NULL, device);
		} else if (device != NULL) {
			char *quoted = g_shell_quote (device);
			char *cmd = g_strdup_printf ("%s %s",
						     config.eject_command,
						     quoted);
			gvm_run_command (device, cmd, NULL, device);
			g_free (cmd);
			g_free (quoted);
		} else {
			gvm_run_command (NULL, config.eject_command,
					 NULL, NULL);
		}
	} else if (g_drive_can_eject (drive)) {
		g_drive_eject_with_operation (drive, G_MOUNT_UNMOUNT_NONE,
					      NULL, NULL, NULL, NULL);
	}

	g_free (device);
}

/*
 * mount_all - attempt to mount all automountable volumes on startup
 */
static void
mount_all (GVolumeMonitor *monitor)
{
	GList *volumes, *l;

	if (!config.automount_media && !config.automount_drives)
		return;

	volumes = g_volume_monitor_get_volumes (monitor);
	for (l = volumes; l != NULL; l = l->next) {
		GVolume *volume = G_VOLUME (l->data);
		GMount *mount;

		mount = g_volume_get_mount (volume);
		if (mount != NULL) {
			g_object_unref (mount);
			continue;
		}

		if (!gvm_should_automount_volume (volume))
			continue;

		startup_mount_volumes = g_list_prepend (startup_mount_volumes,
							g_object_ref (volume));
		g_volume_mount (volume, G_MOUNT_MOUNT_NONE, NULL, NULL,
				gvm_volume_mount_cb, NULL);
	}
	g_list_free_full (volumes, g_object_unref);
}

static void
gvm_unmount_cb (GObject *source_object,
		GAsyncResult *res,
		gpointer user_data)
{
	GMount *mount = G_MOUNT (source_object);
	GError *error = NULL;

	if (!g_mount_unmount_with_operation_finish (mount, res, &error)) {
		warn ("failed to unmount volume: %s\n",
		      error ? error->message : "unknown error");
		g_clear_error (&error);
	}

	if (unmount_pending > 0)
		unmount_pending--;
}

static gboolean
gvm_unmount_timeout_cb (gpointer user_data)
{
	GCancellable *cancellable = G_CANCELLABLE (user_data);

	g_cancellable_cancel (cancellable);
	unmount_pending = 0;

	return FALSE;
}

/*
 * unmount_all - unmount all volumes seen mounted during this g-v-m instance
 */
static void
unmount_all (void)
{
	GList *l;
	GList *mounts_to_unmount;
	GCancellable *cancellable;
	guint timeout_id = 0;

	dbg ("unmounting all volumes that we saw mounted in our life\n");

	mounts_to_unmount = all_mounted_volumes;
	all_mounted_volumes = NULL;

	if (mounts_to_unmount == NULL)
		return;

	cancellable = g_cancellable_new ();
	unmount_pending = 0;

	for (l = mounts_to_unmount; l != NULL; l = l->next) {
		GMount *mount = G_MOUNT (l->data);

		if (g_mount_can_unmount (mount)) {
			char *name = g_mount_get_name (mount);
			dbg ("unmount_all: unmounting %s\n",
			     name ? name : "(unknown)");
			g_free (name);

			unmount_pending++;
			g_mount_unmount_with_operation (
					mount, G_MOUNT_UNMOUNT_NONE,
					NULL, cancellable,
					gvm_unmount_cb, NULL);
		}
	}

	if (unmount_pending > 0) {
		timeout_id = g_timeout_add_seconds (5, gvm_unmount_timeout_cb,
						    cancellable);
		while (unmount_pending > 0)
			g_main_context_iteration (NULL, TRUE);
		if (!g_cancellable_is_cancelled (cancellable))
			g_source_remove (timeout_id);
	}

	g_object_unref (cancellable);
	g_list_free_full (mounts_to_unmount, g_object_unref);
}

static int sigterm_unix_signal_pipe_fds[2];
static GIOChannel *sigterm_iochn;

static void
handle_sigterm (int value)
{
	static const char marker[1] = {'S'};
	ssize_t written;

	/*
	 * Write an 'S' character to the pipe so the GIOChannel watch in the
	 * mainloop handles shutdown safely outside signal context.
	 */
	written = write (sigterm_unix_signal_pipe_fds[1], marker, 1);
	(void) written;
}

static gboolean
sigterm_iochn_data (GIOChannel *source,
		    GIOCondition condition,
		    gpointer user_data)
{
	GError *err = NULL;
	gchar data[1];
	gsize bytes_read;

	/* Empty the pipe */
	if (G_IO_STATUS_NORMAL !=
	    g_io_channel_read_chars (source, data, 1, &bytes_read, &err)) {
		warn ("Error emptying callout notify pipe: %s",
		      err ? err->message : "unknown error");
		g_clear_error (&err);
		return TRUE;
	}

	dbg ("Received SIGTERM, initiating shutdown\n");
	unmount_all ();
	gtk_main_quit ();

	return TRUE;
}

static void
gvm_die (GnomeClient *client, gpointer user_data)
{
	dbg ("Received 'die', initiating shutdown\n");
	unmount_all ();
	gtk_main_quit ();
}

int
main (int argc, char *argv[])
{
	GnomeClient *client;
	guint sigterm_watch_id;

	gnome_program_init (PACKAGE, VERSION, LIBGNOMEUI_MODULE,
			    argc, argv, GNOME_PARAM_NONE);

	bindtextdomain (PACKAGE, GNOMELOCALEDIR);
	bind_textdomain_codeset (PACKAGE, "UTF-8");
	textdomain (PACKAGE);

	client = gnome_master_client ();
	if (gvm_get_clipboard ()) {
		gnome_client_set_restart_style (client, GNOME_RESTART_ANYWAY);
	} else {
		gnome_client_set_restart_style (client, GNOME_RESTART_NEVER);
		warn ("already running?\n");
		return 1;
	}

	g_signal_connect (client, "die", G_CALLBACK (gvm_die), NULL);

	gvm_init_config ();

	volume_monitor = g_volume_monitor_get ();
	if (volume_monitor == NULL) {
		warn ("failed to initialize GVolumeMonitor\n");
		return 1;
	}

	g_signal_connect (volume_monitor, "volume-added",
			  G_CALLBACK (gvm_on_volume_added), NULL);
	g_signal_connect (volume_monitor, "mount-added",
			  G_CALLBACK (gvm_on_mount_added), NULL);
	g_signal_connect (volume_monitor, "mount-removed",
			  G_CALLBACK (gvm_on_mount_removed), NULL);
	g_signal_connect (volume_monitor, "drive-connected",
			  G_CALLBACK (gvm_on_drive_connected), NULL);
	g_signal_connect (volume_monitor, "drive-eject-button",
			  G_CALLBACK (gvm_on_drive_eject_button), NULL);

	/* SIGTERM handling via pipes */
	if (pipe (sigterm_unix_signal_pipe_fds) != 0) {
		warn ("Could not setup pipe, errno=%d", errno);
		return 1;
	}
	sigterm_iochn = g_io_channel_unix_new (sigterm_unix_signal_pipe_fds[0]);
	if (sigterm_iochn == NULL) {
		warn ("Could not create GIOChannel");
		return 1;
	}
	sigterm_watch_id = g_io_add_watch (sigterm_iochn, G_IO_IN,
					   sigterm_iochn_data, NULL);
	signal (SIGTERM, handle_sigterm);

	mount_all (volume_monitor);

	gtk_main ();

	g_source_remove (sigterm_watch_id);
	g_io_channel_unref (sigterm_iochn);
	close (sigterm_unix_signal_pipe_fds[0]);
	close (sigterm_unix_signal_pipe_fds[1]);

	g_list_free_full (startup_mount_volumes, g_object_unref);
	startup_mount_volumes = NULL;
	g_list_free_full (all_mounted_volumes, g_object_unref);
	all_mounted_volumes = NULL;

	g_clear_object (&volume_monitor);
	gvm_free_config_strings ();
	g_clear_object (&config.client);

	return 0;
}
