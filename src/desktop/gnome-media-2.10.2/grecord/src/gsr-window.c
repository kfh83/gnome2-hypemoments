/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 *  Authors: Iain Holmes <iain@prettypeople.org>
 *           Johan Dahlin <johan@gnome.org>
 *
 *  Copyright 2002 Iain Holmes
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the Free
 * Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 *
 * 4th Februrary 2005: Christian Schaller: changed license to LGPL with
 * permission of Iain Holmes, Ronald Bultje, Leontine Binchy (SUN), Johan Dalhin * and Joe Marcus Clarke
 *
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include <gnome.h>
#include <libgnomevfs/gnome-vfs.h>
#include <gconf/gconf-client.h>
#include <gst/gst.h>
#include <bonobo/bonobo-ui-util.h>

#include <profiles/gnome-media-profiles.h>

#include "gnome-recorder.h"
#include "gsr-window.h"

extern GtkWidget *gsr_open_window (const char *filename);
extern void       gsr_quit        (void);

enum {
	PROP_0,
	PROP_LOCATION
};

#define GCONF_DIR           "/apps/gnome-sound-recorder/"
#define KEY_OPEN_DIR        GCONF_DIR "system-state/open-file-directory"
#define KEY_SAVE_DIR        GCONF_DIR "system-state/save-file-directory"
#define KEY_KVPS            GCONF_DIR "UIConf/kvps"
#define KEY_LAST_PROFILE_ID GCONF_DIR "last-profile-id"
#define GST_GCONF_PREFIX    "/system/gstreamer/1.0/"
#define EBUSY_TRY_AGAIN     3000    /* Empirical data */

#define CMD_SET_SENSITIVE(window, key, value)               \
  bonobo_ui_component_set_prop (window->priv->ui_component, \
				"/commands/" key,           \
				"sensitive", value, NULL)


typedef struct _GSRWindowPipeline {
	GstElement *pipeline;
	GstElement *src;
	GstElement *sink;
	guint       bus_watch_id;
	GstState    state;
} GSRWindowPipeline;

struct _GSRWindowPrivate {
	GtkWidget *main_vbox, *ev;
	GtkWidget *scale;
	GtkWidget *profile;
	GtkWidget *rate, *time_sec, *format, *channels;
	GtkWidget *name, *length;

	gulong seek_id;

	BonoboUIContainer *ui_container;
	BonoboUIComponent *ui_component;

	/* Pipelines */
	GSRWindowPipeline *play, *record;
	char *filename, *record_filename;
	char *extension;
	char *working_file; /* Working file: Operations only occur on the
			       working file. The result of that operation then
			       becomes the new working file. */
	int record_fd;

	/* File info */
	int len_secs; /* In seconds */
	int get_length_attempts;

	int n_channels, bitrate, samplerate;
	gboolean has_file;
	gboolean dirty;
	gboolean seek_in_progress;

	guint tick_id;        /* playback tick_callback timeout ID */
	guint length_id;      /* get_length timeout ID */
	guint record_tick_id; /* record_tick_callback timeout ID */
	guint ebusy_id;       /* EBUSY retry timeout ID */
};

static GSRWindowPipeline * make_record_pipeline    (GSRWindow         *window);
static GSRWindowPipeline * make_play_pipeline      (GSRWindow         *window);
static void                gsr_window_finalize     (GObject           *object);
static void                gsr_window_get_property (GObject           *object,
						    guint              prop_id,
						    GValue            *value,
						    GParamSpec        *pspec);
static void                gsr_window_set_property (GObject           *object,
						    guint              prop_id,
						    const GValue      *value,
						    GParamSpec        *pspec);
static void                file_new                (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                file_open               (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                file_save_as            (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                file_save               (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                file_mixer              (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                file_properties         (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                file_close              (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                file_quit               (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                media_play              (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                media_stop              (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                media_record            (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);
static void                help_contents           (BonoboUIComponent *component,
						    GSRWindow         *window,
						    const char        *path);
static void                help_about              (BonoboUIComponent *uic,
						    GSRWindow         *window,
						    const char        *path);

G_DEFINE_TYPE (GSRWindow, gsr_window, BONOBO_TYPE_WINDOW)

static BonoboUIVerb file_verbs[] = {
	BONOBO_UI_VERB ("FileNew",        (BonoboUIVerbFn) file_new),
	BONOBO_UI_VERB ("FileOpen",       (BonoboUIVerbFn) file_open),

	BONOBO_UI_VERB ("FileSave",       (BonoboUIVerbFn) file_save),
	BONOBO_UI_VERB ("FileSaveAs",     (BonoboUIVerbFn) file_save_as),

	BONOBO_UI_VERB ("FileMixer",      (BonoboUIVerbFn) file_mixer),
	BONOBO_UI_VERB ("FileProperties", (BonoboUIVerbFn) file_properties),

	BONOBO_UI_VERB ("FileClose",      (BonoboUIVerbFn) file_close),
	BONOBO_UI_VERB ("FileExit",       (BonoboUIVerbFn) file_quit),

	BONOBO_UI_VERB_END
};

static BonoboUIVerb help_verbs[] = {
	BONOBO_UI_VERB ("HelpContents",   (BonoboUIVerbFn) help_contents),
	BONOBO_UI_VERB ("HelpAbout",      (BonoboUIVerbFn) help_about),

	BONOBO_UI_VERB_END
};

static BonoboUIVerb media_verbs[] = {
	BONOBO_UI_VERB ("MediaPlay",      (BonoboUIVerbFn) media_play),
	BONOBO_UI_VERB ("MediaStop",      (BonoboUIVerbFn) media_stop),
	BONOBO_UI_VERB ("MediaRecord",    (BonoboUIVerbFn) media_record),

	BONOBO_UI_VERB_END
};

static gchar *
gsr_gst_gconf_get_string (const gchar *key)
{
	GConfClient *client;
	gchar *full_key;
	gchar *val;

	client = gconf_client_get_default ();
	full_key = g_strconcat (GST_GCONF_PREFIX, key, NULL);
	val = gconf_client_get_string (client, full_key, NULL);
	g_free (full_key);
	g_object_unref (client);
	return val;
}

static void
show_error_dialog (GtkWindow *window, const gchar *error)
{
	GtkWidget *dialog;

	dialog = gtk_message_dialog_new (window,
					 GTK_DIALOG_DESTROY_WITH_PARENT,
					 GTK_MESSAGE_ERROR,
					 GTK_BUTTONS_CLOSE,
					 "%s", error);

	gtk_dialog_run (GTK_DIALOG (dialog));
	gtk_widget_destroy (dialog);
}

static GstState
get_pipeline_state (GSRWindowPipeline *pipe)
{
	GstState state = GST_STATE_NULL;

	if (pipe == NULL || pipe->pipeline == NULL)
		return GST_STATE_NULL;

	gst_element_get_state (pipe->pipeline, &state, NULL, 0);
	return state;
}

static void
shutdown_pipeline (GSRWindowPipeline *pipe)
{
	if (pipe == NULL)
		return;

	if (pipe->bus_watch_id > 0) {
		g_source_remove (pipe->bus_watch_id);
		pipe->bus_watch_id = 0;
	}
	if (pipe->pipeline != NULL) {
		gst_element_set_state (pipe->pipeline, GST_STATE_NULL);
		gst_object_unref (pipe->pipeline);
		pipe->pipeline = NULL;
	}
	pipe->src = NULL;
	pipe->sink = NULL;
	pipe->state = GST_STATE_NULL;
}

static void
stop_play_timers (GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;

	if (priv->tick_id > 0) {
		g_source_remove (priv->tick_id);
		priv->tick_id = 0;
	}
	if (priv->length_id > 0) {
		g_source_remove (priv->length_id);
		priv->length_id = 0;
	}
}

static void
stop_record_timers (GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;

	if (priv->record_tick_id > 0) {
		g_source_remove (priv->record_tick_id);
		priv->record_tick_id = 0;
	}
}

static char *
seconds_to_string (guint seconds)
{
	int hour, min, sec;

	min = (int) (seconds / 60);
	hour = min / 60;
	min -= (hour * 60);
	sec = (int) seconds - ((hour * 3600) + (min * 60));

	if (hour > 0) {
		return g_strdup_printf ("%d:%02d:%02d", hour, min, sec);
	} else {
		return g_strdup_printf ("%d:%02d", min, sec);
	}
}

static char *
seconds_to_full_string (guint seconds)
{
	int hour, min, sec;

	min = (int) (seconds / 60);
	hour = (min / 60);
	min -= (hour * 60);
	sec = (int) seconds - ((hour * 3600) + (min * 60));

	if (hour > 0) {
		if (min > 0) {
			if (sec > 0) {
				return g_strdup_printf ("%d %s %d %s %d %s",
							hour, hour > 1 ? _("hours") : _("hour"),
							min, min > 1 ? _("minutes") : _("minute"),
							sec, sec > 1 ? _("seconds") : _("second"));
			} else {
				return g_strdup_printf ("%d %s %d %s",
							hour, hour > 1 ? _("hours") : _("hour"),
							min, min > 1 ? _("minutes") : _("minute"));
			}
		} else {
			if (sec > 0) {
				return g_strdup_printf ("%d %s %d %s",
							hour, hour > 1 ? _("hours") : _("hour"),
							sec, sec > 1 ? _("seconds") : _("second"));
			} else {
				return g_strdup_printf ("%d %s",
							hour, hour > 1 ? _("hours") : _("hour"));
			}
		}
	} else {
		if (min > 0) {
			if (sec > 0) {
				return g_strdup_printf ("%d %s %02d %s",
							min, min > 1 ? _("minutes") : _("minute"),
							sec, sec > 1 ? _("seconds") : _("second"));
			} else {
				return g_strdup_printf ("%d %s",
							min, min > 1 ? _("minutes") : _("minute"));
			}
		} else {
			if (sec == 0) {
				return g_strdup_printf ("%d %s",
							sec, _("seconds"));
			} else {
				return g_strdup_printf ("%d %s",
							sec, sec > 1 ? _("seconds") : _("second"));
			}
		}
	}
}

static void
file_new (BonoboUIComponent *uic,
	  GSRWindow *window,
	  const char *path)
{
	gsr_open_window (NULL);
}

static void
file_chooser_open_response_cb (GtkDialog *file_chooser,
			       int response_id,
			       GSRWindow *window)
{
	GConfClient *client;
	char *name;
	char *dirname;

	if (response_id != GTK_RESPONSE_OK)
		goto out;

	name = gtk_file_chooser_get_filename (GTK_FILE_CHOOSER (file_chooser));
	if (name == NULL)
		goto out;

	dirname = g_path_get_dirname (name);

	client = gconf_client_get_default ();
	gconf_client_set_string (client, KEY_OPEN_DIR, dirname, NULL);
	g_object_unref (G_OBJECT (client));
	g_free (dirname);

	if (window->priv->has_file == TRUE) {
		/* Just open a new window with the file */
		gsr_open_window (name);
	} else {
		/* Set the file in this window */
		g_object_set (G_OBJECT (window), "location", name, NULL);
	}

	g_free (name);

 out:
	gtk_widget_destroy (GTK_WIDGET (file_chooser));
}

static void
file_open (BonoboUIComponent *uic,
	   GSRWindow *window,
	   const char *path)
{
	GtkWidget *file_chooser;
	GConfClient *client;
	char *directory;

	file_chooser = gtk_file_chooser_dialog_new (_("Open a file"),
						    GTK_WINDOW (window),
						    GTK_FILE_CHOOSER_ACTION_OPEN,
						    GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
						    GTK_STOCK_OPEN, GTK_RESPONSE_OK,
						    NULL);

	client = gconf_client_get_default ();
	directory = gconf_client_get_string (client, KEY_OPEN_DIR, NULL);
	if (directory != NULL && *directory != 0) {
		gtk_file_chooser_set_current_folder (GTK_FILE_CHOOSER (file_chooser), directory);
	}
	g_object_unref (G_OBJECT (client));
	g_free (directory);

	g_signal_connect (G_OBJECT (file_chooser), "response",
			  G_CALLBACK (file_chooser_open_response_cb), window);
	gtk_widget_show (file_chooser);
}

static gboolean
is_set_ebusy_timeout (GSRWindow *window)
{
	return window->priv->ebusy_id != 0;
}

static void
clear_ebusy_timeout (GSRWindow *window)
{
	if (window->priv->ebusy_id != 0) {
		g_source_remove (window->priv->ebusy_id);
		window->priv->ebusy_id = 0;
	}
}

static gboolean
handle_ebusy_error (GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;

	priv->ebusy_id = 0;

	if (priv->play && priv->play->pipeline) {
		gst_element_set_state (priv->play->pipeline, GST_STATE_NULL);
		gst_element_set_state (priv->play->pipeline, GST_STATE_PLAYING);
	} else if (priv->record && priv->record->pipeline) {
		gst_element_set_state (priv->record->pipeline, GST_STATE_NULL);
		gst_element_set_state (priv->record->pipeline, GST_STATE_PLAYING);
	} else {
		g_warning ("Don't know which pipeline to reset");
	}

	/* Try only once */
	return FALSE;
}

static GtkWidget *
gsr_button_new_with_stock_image (const gchar *text, const gchar *stock_id)
{
	GtkWidget *button;
	GtkStockItem item;
	GtkWidget *label;
	GtkWidget *image;
	GtkWidget *hbox;
	GtkWidget *align;

	button = gtk_button_new ();

	if (GTK_BIN (button)->child)
		gtk_container_remove (GTK_CONTAINER (button),
				      GTK_BIN (button)->child);

	if (gtk_stock_lookup (stock_id, &item)) {
		label = gtk_label_new_with_mnemonic (text);

		gtk_label_set_mnemonic_widget (GTK_LABEL (label), GTK_WIDGET (button));

		image = gtk_image_new_from_stock (stock_id, GTK_ICON_SIZE_BUTTON);
		hbox = gtk_hbox_new (FALSE, 2);

		align = gtk_alignment_new (0.5, 0.5, 0.0, 0.0);

		gtk_box_pack_start (GTK_BOX (hbox), image, FALSE, FALSE, 0);
		gtk_box_pack_end (GTK_BOX (hbox), label, FALSE, FALSE, 0);

		gtk_container_add (GTK_CONTAINER (button), align);
		gtk_container_add (GTK_CONTAINER (align), hbox);

		gtk_widget_show_all (align);

		return button;
	}

	label = gtk_label_new_with_mnemonic (text);
	gtk_label_set_mnemonic_widget (GTK_LABEL (label), GTK_WIDGET (button));
	gtk_misc_set_alignment (GTK_MISC (label), 0.5, 0.5);

	gtk_widget_show (label);
	gtk_container_add (GTK_CONTAINER (button), label);

	return button;
}

static GtkWidget *
gsr_dialog_add_button (GtkDialog *dialog, const gchar *text, const gchar *stock_id, gint response_id)
{
	GtkWidget *button;

	g_return_val_if_fail (GTK_IS_DIALOG (dialog), NULL);
	g_return_val_if_fail (text != NULL, NULL);
	g_return_val_if_fail (stock_id != NULL, NULL);

	button = gsr_button_new_with_stock_image (text, stock_id);
	g_return_val_if_fail (button != NULL, NULL);

	GTK_WIDGET_SET_FLAGS (button, GTK_CAN_DEFAULT);

	gtk_widget_show (button);

	gtk_dialog_add_action_widget (dialog, button, response_id);

	return button;
}

static gboolean
replace_existing_file (GtkWindow *parent,
		       const gchar *file_name)
{
	GtkWidget *message_dialog;
	gchar *msg;
	gint ret;

	g_return_val_if_fail (file_name != NULL, FALSE);

	msg = g_strdup_printf (_("A file named \"%s\" already exists. \n"
				 "Do you want to replace it with the "
				 "one you are saving?"),
			       file_name);

	message_dialog = gtk_message_dialog_new (parent,
						 GTK_DIALOG_DESTROY_WITH_PARENT,
						 GTK_MESSAGE_QUESTION,
						 GTK_BUTTONS_NONE,
						 "%s", msg);
	g_free (msg);

	/* Add cancel button */
	gtk_dialog_add_button (GTK_DIALOG (message_dialog),
			       GTK_STOCK_CANCEL,
			       GTK_RESPONSE_CANCEL);
	/* Add replace button */
	gsr_dialog_add_button (GTK_DIALOG (message_dialog), _("_Replace"),
			       GTK_STOCK_REFRESH,
			       GTK_RESPONSE_YES);

	gtk_dialog_set_default_response (GTK_DIALOG (message_dialog), GTK_RESPONSE_CANCEL);
	gtk_window_set_resizable (GTK_WINDOW (message_dialog), FALSE);
	ret = gtk_dialog_run (GTK_DIALOG (message_dialog));
	gtk_widget_destroy (message_dialog);

	return (ret == GTK_RESPONSE_YES);
}

static void
do_save_file (GSRWindow *window,
	      const char *_name)
{
	GSRWindowPrivate *priv;
	GMAudioProfile *profile;
	const char *ext;
	char *tmp, *src, *name;
	GnomeVFSURI *src_uri, *dst_uri;

	priv = window->priv;

	profile = gm_audio_profile_choose_get_active (priv->profile);
	ext = (profile != NULL) ? gm_audio_profile_get_extension (profile) : "wav";
	if (ext == NULL || *ext == '\0')
		ext = "wav";

	if (g_str_has_suffix (_name, ext))
		name = g_strdup (_name);
	else
		name = g_strdup_printf ("%s.%s", _name, ext);

	if (g_file_test (name, G_FILE_TEST_EXISTS)) {
		if (!replace_existing_file (GTK_WINDOW (window), name)) {
			g_free (name);
			return;
		}
	}

	tmp = g_strdup_printf ("file://%s", name);
	src = g_strdup_printf ("file://%s", priv->record_filename);
	src_uri = gnome_vfs_uri_new (src);
	dst_uri = gnome_vfs_uri_new (tmp);
	g_free (src);
	if (src_uri && dst_uri) {
		GnomeVFSResult result;
		result = gnome_vfs_xfer_uri (src_uri, dst_uri,
			GNOME_VFS_XFER_DEFAULT,
			GNOME_VFS_XFER_ERROR_MODE_ABORT,
			GNOME_VFS_XFER_OVERWRITE_MODE_REPLACE,
			NULL, NULL);
		if (result == GNOME_VFS_OK) {
			char *title, *short_name;
			g_free (priv->filename);
			priv->filename = g_strdup (name);
			short_name = g_path_get_basename (priv->filename);
			title = g_strdup_printf ("%s - Sound Recorder",
				short_name);
			gtk_window_set_title (GTK_WINDOW (window), title);
			gtk_label_set_text (GTK_LABEL (priv->name), short_name);
			priv->dirty = FALSE;
			g_free (short_name);
			g_free (title);
		} else {
			gchar *error_message;

			error_message = g_strdup_printf (_("Could not save the file \" %s\""), gnome_vfs_result_to_string (result));
			show_error_dialog (GTK_WINDOW (window), error_message);
			g_free (error_message);
		}
		gnome_vfs_uri_unref (src_uri);
		gnome_vfs_uri_unref (dst_uri);
	} else {
		gchar *error_message;

		error_message = g_strdup_printf (_("Could not save the file \"%s\""), name);
		show_error_dialog (GTK_WINDOW (window), error_message);
		g_free (error_message);
	}

	g_free (name);
	g_free (tmp);
}

static void
file_chooser_save_response_cb (GtkDialog *file_chooser,
			       int response_id,
			       GSRWindow *window)
{
	GConfClient *client;
	char *name;
	char *dirname;

	if (response_id != GTK_RESPONSE_OK)
		goto out;

	name = gtk_file_chooser_get_filename (GTK_FILE_CHOOSER (file_chooser));
	if (name == NULL)
		goto out;

	dirname = g_path_get_dirname (name);

	client = gconf_client_get_default ();
	gconf_client_set_string (client, KEY_SAVE_DIR, dirname, NULL);
	g_object_unref (G_OBJECT (client));
	g_free (dirname);

	do_save_file (window, name);
	g_free (name);

 out:
	gtk_widget_destroy (GTK_WIDGET (file_chooser));
}

static void
file_save_as (BonoboUIComponent *uic,
	      GSRWindow *window,
	      const char *path)
{
	GtkWidget *file_chooser;
	GConfClient *client;
	char *directory;

	file_chooser = gtk_file_chooser_dialog_new (_("Save file as"),
						    GTK_WINDOW (window),
						    GTK_FILE_CHOOSER_ACTION_SAVE,
						    GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
						    GTK_STOCK_SAVE, GTK_RESPONSE_OK,
						    NULL);

	client = gconf_client_get_default ();
	directory = gconf_client_get_string (client, KEY_SAVE_DIR, NULL);
	if (directory != NULL && *directory != 0) {
		gtk_file_chooser_set_current_folder (GTK_FILE_CHOOSER (file_chooser), directory);
	}
	g_object_unref (G_OBJECT (client));
	g_free (directory);

	if (window->priv->filename != NULL) {
		char *basename;
		gchar *filename, *filename_ext, *extension;
		gsize length;
		GMAudioProfile *profile;
		const char *ext;

		basename = g_path_get_basename (window->priv->filename);
		length = strlen (basename);
		extension = strrchr (basename, '.');

		if (extension != NULL) {
			length = length - strlen (extension);
		}

		filename = g_strndup (basename, length);
		profile = gm_audio_profile_choose_get_active (window->priv->profile);
		ext = (profile != NULL) ? gm_audio_profile_get_extension (profile) : "wav";
		if (ext == NULL || *ext == '\0')
			ext = "wav";

		g_free (window->priv->extension);
		window->priv->extension = g_strdup (ext);
		filename_ext = g_strdup_printf ("%s.%s", filename, window->priv->extension);
		gtk_file_chooser_set_current_name (GTK_FILE_CHOOSER (file_chooser),
						   filename_ext);
		g_free (filename);
		g_free (filename_ext);
		g_free (basename);
	}

	g_signal_connect (G_OBJECT (file_chooser), "response",
			  G_CALLBACK (file_chooser_save_response_cb), window);
	gtk_widget_show (file_chooser);
}

static void
file_save (BonoboUIComponent *uic,
	   GSRWindow *window,
	   const char *path)
{
	if (window->priv->filename == NULL ||
	    /* Translator comment: Untitled here implies a track without a
	     * name. See also the translation in gnome-recorder.c:94. Those
	     * two strings should match! If the track is unnamed, we will
	     * open the save-as dialog here, else we'll use the given file
	     * to save to. */
	    g_strrstr (window->priv->filename, _("Untitled")) != NULL) {
		file_save_as (uic, window, NULL);
	} else {
		do_save_file (window, window->priv->filename);
	}
}

static void
file_mixer (BonoboUIComponent *uic,
	    GSRWindow *window,
	    const char *path)
{
	char *mixer_path;
	char *argv[2] = {NULL, NULL};
	GError *error = NULL;
	gboolean ret;

	/* Open the mixer */
	mixer_path = g_find_program_in_path ("gnome-volume-control");
	if (mixer_path == NULL) {
		char *tmp;
		tmp = g_strdup_printf (_("%s is not installed in the path."), "gnome-volume-control");
		show_error_dialog (GTK_WINDOW (window), tmp);
		g_free (tmp);
		return;
	}

	argv[0] = mixer_path;
	ret = g_spawn_async (NULL, argv, NULL, 0, NULL, NULL, NULL, &error);
	if (ret == FALSE) {
		char *tmp;
		tmp = g_strdup_printf (_("There was an error starting %s: %s"),
				       mixer_path, error->message);
		show_error_dialog (GTK_WINDOW (window), tmp);
		g_free (tmp);
		g_error_free (error);
	}

	g_free (mixer_path);
}

static GtkWidget *
make_title_label (const char *text)
{
	GtkWidget *label;
	char *fulltext;

	fulltext = g_strdup_printf ("<span weight=\"bold\">%s</span>", text);
	label = gtk_label_new (fulltext);
	g_free (fulltext);

	gtk_label_set_use_markup (GTK_LABEL (label), TRUE);
	gtk_misc_set_alignment (GTK_MISC (label), 0, 0.0);
	return label;
}

static GtkWidget *
make_info_label (const char *text)
{
	GtkWidget *label;

	label = gtk_label_new (text);
	gtk_misc_set_alignment (GTK_MISC (label), 0, 0.5);
	gtk_label_set_selectable (GTK_LABEL (label), TRUE);
	gtk_label_set_line_wrap (GTK_LABEL (label), TRUE);

	return label;
}

static void
pack_table_widget (GtkWidget *table,
		   GtkWidget *widget,
		   guint left,
		   guint top)
{
	gtk_table_attach (GTK_TABLE (table), widget,
			  left, left + 1, top, top + 1,
			  GTK_FILL, GTK_FILL, 0, 0);
}

struct _file_props {
	GtkWidget *dialog;

	GtkWidget *dirname;
	GtkWidget *filename;
	GtkWidget *size;
	GtkWidget *length;
	GtkWidget *samplerate;
	GtkWidget *channels;
	GtkWidget *bitrate;
};

static void
fill_in_information (GSRWindow *window,
		     struct _file_props *fp)
{
	char *text;
	char *name;
	struct stat buf;

	/* dirname */
	text = g_path_get_dirname (window->priv->filename);
	gtk_label_set_text (GTK_LABEL (fp->dirname), text);
	g_free (text);

	/* filename */
	name = g_path_get_basename (window->priv->filename);
	if (window->priv->dirty) {
		text = g_strdup_printf (_("%s (Has not been saved)"), name);
	} else {
		text = g_strdup (name);
	}
	gtk_label_set_text (GTK_LABEL (fp->filename), text);
	g_free (text);
	g_free (name);

	/* Size */
	if (stat (window->priv->working_file, &buf) == 0) {
		char *human;
		human = gnome_vfs_format_file_size_for_display ((GnomeVFSFileSize) buf.st_size);

		text = g_strdup_printf (ngettext ("%s (%llu byte)", "%s (%llu bytes)",
						  (unsigned long) buf.st_size),
					human, (unsigned long long) buf.st_size);
		g_free (human);
	} else {
		text = g_strdup (_("Unknown size"));
	}
	gtk_label_set_text (GTK_LABEL (fp->size), text);
	g_free (text);

	/* Length */
	if (window->priv->len_secs == 0) {
		text = g_strdup (_("Unknown"));
	} else {
		text = seconds_to_full_string ((guint) window->priv->len_secs);
	}
	gtk_label_set_text (GTK_LABEL (fp->length), text);
	g_free (text);

	/* sample rate */
	if (window->priv->samplerate == 0) {
		text = g_strdup (_("Unknown"));
	} else {
		text = g_strdup_printf (_("%.1f kHz"), (float) window->priv->samplerate / 1000.0f);
	}
	gtk_label_set_text (GTK_LABEL (fp->samplerate), text);
	g_free (text);

	/* bit rate */
	if (window->priv->bitrate == 0) {
		text = g_strdup (_("Unknown"));
	} else {
		text = g_strdup_printf (_("%.0f kb/s"), (float) window->priv->bitrate / 1000.0f);
	}
	gtk_label_set_text (GTK_LABEL (fp->bitrate), text);
	g_free (text);

	/* channels */
	switch (window->priv->n_channels) {
	case 0:
		text = g_strdup (_("Unknown"));
		break;

	case 1:
		text = g_strdup (_("1 (mono)"));
		break;

	case 2:
		text = g_strdup (_("2 (stereo)"));
		break;

	default:
		text = g_strdup_printf ("%d", window->priv->n_channels);
		break;
	}
	gtk_label_set_text (GTK_LABEL (fp->channels), text);
	g_free (text);
}

static void
dialog_closed_cb (GtkDialog *dialog,
		  gint response_id,
		  struct _file_props *fp)
{
	gtk_widget_destroy (fp->dialog);
	g_free (fp);
}

static void
file_properties (BonoboUIComponent *uic,
		 GSRWindow *window,
		 const char *path)
{
	GtkWidget *dialog, *vbox, *inner_vbox, *hbox, *table, *label;
	char *title, *shortname;
	struct _file_props *fp;

	shortname = g_path_get_basename (window->priv->filename);
	title = g_strdup_printf (_("%s Information"), shortname);
	g_free (shortname);

	dialog = gtk_dialog_new_with_buttons (title, GTK_WINDOW (window),
					      GTK_DIALOG_DESTROY_WITH_PARENT,
					      GTK_STOCK_CLOSE, GTK_RESPONSE_CLOSE, NULL);
	g_free (title);
	gtk_window_set_resizable (GTK_WINDOW (dialog), FALSE);
	fp = g_new (struct _file_props, 1);
	fp->dialog = dialog;

	g_signal_connect (G_OBJECT (dialog), "response",
			  G_CALLBACK (dialog_closed_cb), fp);

	vbox = gtk_vbox_new (FALSE, 12);
	gtk_container_set_border_width (GTK_CONTAINER (vbox), 6);
	gtk_box_pack_start (GTK_BOX (GTK_DIALOG (dialog)->vbox), vbox, TRUE, TRUE, 0);

	inner_vbox = gtk_vbox_new (FALSE, 6);
	gtk_box_pack_start (GTK_BOX (vbox), inner_vbox, FALSE, FALSE, 0);

	label = make_title_label (_("File Information"));
	gtk_box_pack_start (GTK_BOX (inner_vbox), label, FALSE, FALSE, 0);

	hbox = gtk_hbox_new (FALSE, 0);
	gtk_box_pack_start (GTK_BOX (inner_vbox), hbox, TRUE, TRUE, 0);

	label = gtk_label_new ("    ");
	gtk_box_pack_start (GTK_BOX (hbox), label, FALSE, FALSE, 0);

	/* File properties */
	table = gtk_table_new (3, 2, FALSE);
	gtk_table_set_col_spacings (GTK_TABLE (table), 12);
	gtk_box_pack_start (GTK_BOX (hbox), table, TRUE, TRUE, 0);

	label = make_info_label (_("Folder:"));
	pack_table_widget (table, label, 0, 0);

	fp->dirname = make_info_label ("");
	pack_table_widget (table, fp->dirname, 1, 0);

	label = make_info_label (_("Filename:"));
	pack_table_widget (table, label, 0, 1);

	fp->filename = make_info_label ("");
	pack_table_widget (table, fp->filename, 1, 1);

	label = make_info_label (_("File size:"));
	pack_table_widget (table, label, 0, 2);

	fp->size = make_info_label ("");
	pack_table_widget (table, fp->size, 1, 2);

	inner_vbox = gtk_vbox_new (FALSE, 6);
	gtk_box_pack_start (GTK_BOX (vbox), inner_vbox, FALSE, FALSE, 0);

	label = make_title_label (_("Audio Information"));
	gtk_box_pack_start (GTK_BOX (inner_vbox), label, FALSE, FALSE, 0);

	hbox = gtk_hbox_new (FALSE, 0);
	gtk_box_pack_start (GTK_BOX (inner_vbox), hbox, TRUE, TRUE, 0);

	label = gtk_label_new ("    ");
	gtk_box_pack_start (GTK_BOX (hbox), label, FALSE, FALSE, 0);

	/* Audio info */
	table = gtk_table_new (4, 2, FALSE);
	gtk_table_set_col_spacings (GTK_TABLE (table), 12);
	gtk_box_pack_start (GTK_BOX (hbox), table, TRUE, TRUE, 0);

	label = make_info_label (_("File duration:"));
	pack_table_widget (table, label, 0, 0);

	fp->length = make_info_label ("");
	pack_table_widget (table, fp->length, 1, 0);

	label = make_info_label (_("Number of channels:"));
	pack_table_widget (table, label, 0, 1);

	fp->channels = make_info_label ("");
	pack_table_widget (table, fp->channels, 1, 1);

	label = make_info_label (_("Sample rate:"));
	pack_table_widget (table, label, 0, 2);

	fp->samplerate = make_info_label ("");
	pack_table_widget (table, fp->samplerate, 1, 2);

	label = make_info_label (_("Bit rate:"));
	pack_table_widget (table, label, 0, 3);

	fp->bitrate = make_info_label ("");
	pack_table_widget (table, fp->bitrate, 1, 3);

	fill_in_information (window, fp);
	gtk_widget_show_all (dialog);
}

void
gsr_window_close (GSRWindow *window)
{
	gtk_widget_destroy (GTK_WIDGET (window));
}

static void
file_close (BonoboUIComponent *uic,
	    GSRWindow *window,
	    const char *path)
{
	gsr_window_close (window);
}

static void
file_quit (BonoboUIComponent *uic,
	   GSRWindow *window,
	   const char *path)
{
	gsr_quit ();
}

static void
help_contents (BonoboUIComponent *component,
	       GSRWindow *window,
	       const char *path)
{
	GError *error = NULL;

	gnome_help_display ("gnome-sound-recorder.xml", NULL, &error);

	if (error != NULL) {
		g_warning ("%s", error->message);
		g_error_free (error);
	}
}

static void
help_about (BonoboUIComponent *uic,
	    GSRWindow *window,
	    const char *path)
{
	static GtkWidget *about = NULL;
	GdkPixbuf *pixbuf = NULL;
	const char *authors[2] = {"Iain Holmes <iain@prettypeople.org>", NULL};
	const char *documentors[2] = {"Sun Microsystems", NULL};

	if (about != NULL) {
		gdk_window_raise (about->window);
		gdk_window_show (about->window);
	} else {
		pixbuf = gdk_pixbuf_new_from_file (GNOME_ICONDIR "/gnome-grecord.png", NULL);
		about = gnome_about_new (_("Sound Recorder"), VERSION,
					 "Copyright \xc2\xa9 2002 Iain Holmes",
					 _("A sound recorder for GNOME"),
					 authors, documentors, NULL, pixbuf);

		if (pixbuf != NULL)
			g_object_unref (pixbuf);

		g_signal_connect (G_OBJECT (about), "destroy",
				  G_CALLBACK (gtk_widget_destroyed), &about);
		gtk_window_set_transient_for (GTK_WINDOW (about), GTK_WINDOW (window));
		gtk_widget_show (about);
	}
}

static void
query_play_audio_caps (GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;
	GstPad *pad = NULL;

	if (priv->play == NULL || priv->play->pipeline == NULL)
		return;

	g_signal_emit_by_name (priv->play->pipeline, "get-audio-pad", 0, &pad);
	if (pad != NULL) {
		GstCaps *caps = gst_pad_get_current_caps (pad);
		if (caps != NULL) {
			GstStructure *s = gst_caps_get_structure (caps, 0);
			if (s != NULL) {
				gint val;
				if (gst_structure_get_int (s, "channels", &val))
					priv->n_channels = val;
				if (gst_structure_get_int (s, "rate", &val))
					priv->samplerate = val;
			}
			gst_caps_unref (caps);
		}
		gst_object_unref (pad);
	}
}

static void
media_play (BonoboUIComponent *uic,
	    GSRWindow *window,
	    const char *path)
{
	GSRWindowPrivate *priv = window->priv;
	gchar *uri;
	GError *err = NULL;

	if (priv->has_file == FALSE || priv->filename == NULL)
		return;

	if (priv->record && get_pipeline_state (priv->record) == GST_STATE_PLAYING) {
		gst_element_set_state (priv->record->pipeline, GST_STATE_READY);
	}

	if (priv->play != NULL) {
		stop_play_timers (window);
		shutdown_pipeline (priv->play);
		g_free (priv->play);
		priv->play = NULL;
	}

	priv->play = make_play_pipeline (window);
	if (priv->play == NULL)
		return;

	uri = gst_filename_to_uri (priv->filename, &err);
	if (uri == NULL) {
		if (err != NULL) {
			show_error_dialog (GTK_WINDOW (window), err->message);
			g_error_free (err);
		}
		shutdown_pipeline (priv->play);
		g_free (priv->play);
		priv->play = NULL;
		return;
	}

	g_object_set (G_OBJECT (priv->play->pipeline), "uri", uri, NULL);
	g_free (uri);

	gst_element_set_state (priv->play->pipeline, GST_STATE_PLAYING);
}

static void
media_stop (BonoboUIComponent *uic,
	    GSRWindow *window,
	    const char *path)
{
	GSRWindowPrivate *priv = window->priv;

	/* Work out what is playing or recording */
	if (priv->play && get_pipeline_state (priv->play) == GST_STATE_PLAYING) {
		stop_play_timers (window);
		gst_element_set_state (priv->play->pipeline, GST_STATE_READY);
	} else if (priv->record && get_pipeline_state (priv->record) == GST_STATE_PLAYING) {
		GstBus *bus;

		stop_record_timers (window);
		gst_element_send_event (priv->record->pipeline, gst_event_new_eos ());
		bus = gst_element_get_bus (priv->record->pipeline);
		if (bus != NULL) {
			GstMessage *msg = gst_bus_timed_pop_filtered (bus,
								      GST_SECOND / 2,
								      GST_MESSAGE_EOS | GST_MESSAGE_ERROR);
			if (msg != NULL)
				gst_message_unref (msg);
			gst_object_unref (bus);
		}
		gst_element_set_state (priv->record->pipeline, GST_STATE_NULL);

		g_free (priv->working_file);
		priv->working_file = g_strdup (priv->record_filename);

		g_free (priv->filename);
		priv->filename = g_strdup (priv->record_filename);

		priv->dirty = TRUE;
		priv->has_file = TRUE;

		gtk_adjustment_set_value (GTK_RANGE (priv->scale)->adjustment, 0.0);
		gtk_widget_set_sensitive (priv->scale, FALSE);
		gtk_widget_set_sensitive (priv->profile, TRUE);
		CMD_SET_SENSITIVE (window, "MediaStop", "0");
		CMD_SET_SENSITIVE (window, "MediaPlay", "1");
		CMD_SET_SENSITIVE (window, "MediaRecord", "1");
		CMD_SET_SENSITIVE (window, "FileSave", "1");
		CMD_SET_SENSITIVE (window, "FileSaveAs", "1");
		bonobo_ui_component_set_status (priv->ui_component, _("Ready"), NULL);
	}
}

static void
media_record (BonoboUIComponent *uic,
	      GSRWindow *window,
	      const char *path)
{
	GSRWindowPrivate *priv = window->priv;

	if (priv->play && get_pipeline_state (priv->play) == GST_STATE_PLAYING) {
		stop_play_timers (window);
		gst_element_set_state (priv->play->pipeline, GST_STATE_READY);
	}

	if (priv->record != NULL) {
		stop_record_timers (window);
		shutdown_pipeline (priv->record);
		g_free (priv->record);
		priv->record = NULL;
	}

	priv->record = make_record_pipeline (window);
	if (priv->record == NULL)
		return;

	g_object_set (G_OBJECT (priv->record->sink),
		      "location", priv->record_filename,
		      NULL);
	priv->len_secs = 0;
	gst_element_set_state (priv->record->pipeline, GST_STATE_PLAYING);
}

static void
gsr_menu_setup (GSRWindow *window)
{
	BonoboUIComponent *uic;

	uic = window->priv->ui_component;
	bonobo_ui_component_add_verb_list_with_data (uic, file_verbs, window);
	bonobo_ui_component_add_verb_list_with_data (uic, media_verbs, window);
	bonobo_ui_component_add_verb_list_with_data (uic, help_verbs, window);
}

static gboolean
get_length (GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;
	gint64 value = 0;
	gboolean query_worked = FALSE;

	if (priv->play != NULL && priv->play->pipeline != NULL) {
		query_worked = gst_element_query_duration (priv->play->pipeline,
							   GST_FORMAT_TIME,
							   &value);
	}

	if (query_worked && value > 0) {
		char *len_str;

		priv->len_secs = (int) (value / GST_SECOND);
		len_str = seconds_to_full_string ((guint) priv->len_secs);
		gtk_label_set_text (GTK_LABEL (priv->length), len_str);
		g_free (len_str);

		query_play_audio_caps (window);

		priv->length_id = 0;
		return FALSE;
	} else {
		if (priv->get_length_attempts-- < 1) {
			/* Attempts to get length ran out. */
			gtk_label_set_text (GTK_LABEL (priv->length), _("Unknown"));
			priv->length_id = 0;
			return FALSE;
		}
	}

	if (get_pipeline_state (priv->play) != GST_STATE_PLAYING) {
		priv->length_id = 0;
		return FALSE;
	}

	return TRUE;
}

static gboolean
seek_started (GtkRange *range, GdkEventButton *event,
	      GSRWindow *window)
{
	g_return_val_if_fail (window->priv != NULL, FALSE);
	window->priv->seek_in_progress = TRUE;
	return FALSE;
}

static gboolean
seek_to (GtkRange *range, GdkEventButton *gdkevent,
	 GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;
	double value = range->adjustment->value;
	gint64 seek_time;
	GstState old_state;

	priv->seek_in_progress = FALSE;

	if (priv->play == NULL || priv->play->pipeline == NULL || priv->len_secs <= 0)
		return FALSE;

	old_state = get_pipeline_state (priv->play);
	if (old_state == GST_STATE_READY || old_state == GST_STATE_NULL)
		return FALSE;

	seek_time = (gint64) ((value / 100.0) * (double) priv->len_secs * (double) GST_SECOND);
	gst_element_seek_simple (priv->play->pipeline,
				 GST_FORMAT_TIME,
				 GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
				 seek_time);

	return FALSE;
}

static gboolean
tick_callback (GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;
	gint64 value = 0;
	gboolean query_worked = FALSE;

	if (priv->play == NULL || get_pipeline_state (priv->play) != GST_STATE_PLAYING) {
		priv->tick_id = 0;
		return FALSE;
	}

	if (priv->len_secs == 0) {
		if (priv->get_length_attempts <= 0) {
			priv->tick_id = 0;
			return FALSE;
		}
		return TRUE;
	}

	if (priv->seek_in_progress)
		return TRUE;

	query_worked = gst_element_query_position (priv->play->pipeline,
						   GST_FORMAT_TIME,
						   &value);
	if (query_worked && priv->len_secs > 0) {
		double percentage;

		percentage = ((double) value / ((double) priv->len_secs * (double) GST_SECOND)) * 100.0;
		if (percentage < 0.0)
			percentage = 0.0;
		if (percentage > 100.0)
			percentage = 100.0;
		gtk_adjustment_set_value (GTK_RANGE (priv->scale)->adjustment, percentage);
	}

	return TRUE;
}

static gboolean
record_tick_callback (GSRWindow *window)
{
	GSRWindowPrivate *priv = window->priv;
	int secs;
	gint64 value = 0;
	gboolean query_worked = FALSE;

	if (priv->record == NULL || get_pipeline_state (priv->record) != GST_STATE_PLAYING) {
		priv->record_tick_id = 0;
		return FALSE;
	}

	if (priv->seek_in_progress)
		return TRUE;

	query_worked = gst_element_query_position (priv->record->pipeline,
						   GST_FORMAT_TIME,
						   &value);
	if (query_worked && value >= 0) {
		gchar *len_str;
		secs = (int) (value / GST_SECOND);

		len_str = seconds_to_full_string ((guint) secs);
		priv->len_secs = secs;
		gtk_label_set_text (GTK_LABEL (priv->length), len_str);
		g_free (len_str);
	}

	return TRUE;
}

static void
play_handle_state_changed (GSRWindow *window, GstState new_state)
{
	GSRWindowPrivate *priv = window->priv;

	switch (new_state) {
	case GST_STATE_PLAYING:
		if (priv->tick_id == 0) {
			priv->tick_id = g_timeout_add (200, (GSourceFunc) tick_callback, window);
		}
		if (priv->len_secs == 0 && priv->length_id == 0) {
			priv->get_length_attempts = 16;
			priv->length_id = g_timeout_add (200, (GSourceFunc) get_length, window);
		}
		query_play_audio_caps (window);

		CMD_SET_SENSITIVE (window, "MediaStop", "1");
		CMD_SET_SENSITIVE (window, "MediaPlay", "0");
		CMD_SET_SENSITIVE (window, "MediaRecord", "0");
		CMD_SET_SENSITIVE (window, "FileSave", "0");
		CMD_SET_SENSITIVE (window, "FileSaveAs", "0");

		bonobo_ui_component_set_status (priv->ui_component,
						_("Playing..."), NULL);
		gtk_widget_set_sensitive (priv->scale, TRUE);
		clear_ebusy_timeout (window);
		break;

	case GST_STATE_NULL:
	case GST_STATE_READY:
		stop_play_timers (window);
		gtk_adjustment_set_value (GTK_RANGE (priv->scale)->adjustment, 0.0);
		gtk_widget_set_sensitive (priv->scale, FALSE);
		/* fall through */
	case GST_STATE_PAUSED:
		CMD_SET_SENSITIVE (window, "MediaStop", "0");
		CMD_SET_SENSITIVE (window, "MediaPlay", priv->has_file ? "1" : "0");
		CMD_SET_SENSITIVE (window, "MediaRecord", "1");
		CMD_SET_SENSITIVE (window, "FileSave", priv->dirty ? "1" : "0");
		CMD_SET_SENSITIVE (window, "FileSaveAs", priv->has_file ? "1" : "0");

		bonobo_ui_component_set_status (priv->ui_component,
						_("Ready"), NULL);
		break;
	default:
		break;
	}
}

static gboolean
play_bus_watch_cb (GstBus *bus, GstMessage *message, gpointer data)
{
	GSRWindow *window = GSR_WINDOW (data);
	GSRWindowPrivate *priv = window->priv;

	if (priv == NULL || priv->play == NULL)
		return FALSE;

	switch (GST_MESSAGE_TYPE (message)) {
	case GST_MESSAGE_EOS:
		stop_play_timers (window);
		gst_element_set_state (priv->play->pipeline, GST_STATE_READY);
		play_handle_state_changed (window, GST_STATE_READY);
		break;

	case GST_MESSAGE_ERROR: {
		GError *error = NULL;
		gchar *debug = NULL;

		gst_message_parse_error (message, &error, &debug);
		g_free (debug);

		if (error != NULL &&
		    error->domain == GST_RESOURCE_ERROR &&
		    error->code == GST_RESOURCE_ERROR_BUSY &&
		    !is_set_ebusy_timeout (window)) {
			priv->ebusy_id = g_timeout_add (EBUSY_TRY_AGAIN,
							(GSourceFunc) handle_ebusy_error,
							window);
			CMD_SET_SENSITIVE (window, "FileSave", "0");
			CMD_SET_SENSITIVE (window, "FileSaveAs", "0");
			CMD_SET_SENSITIVE (window, "MediaPlay", "0");
			CMD_SET_SENSITIVE (window, "MediaRecord", "0");
			g_error_free (error);
			return TRUE;
		}

		clear_ebusy_timeout (window);
		if (error != NULL) {
			show_error_dialog (GTK_WINDOW (window), error->message);
			g_error_free (error);
		}
		stop_play_timers (window);
		gst_element_set_state (priv->play->pipeline, GST_STATE_NULL);
		play_handle_state_changed (window, GST_STATE_READY);
		break;
	}

	case GST_MESSAGE_STATE_CHANGED:
		if (GST_MESSAGE_SRC (message) == GST_OBJECT (priv->play->pipeline)) {
			GstState old_state, new_state;
			gst_message_parse_state_changed (message, &old_state, &new_state, NULL);
			priv->play->state = new_state;
			play_handle_state_changed (window, new_state);
		}
		break;

	case GST_MESSAGE_TAG: {
		GstTagList *tags = NULL;
		guint bitrate = 0;

		gst_message_parse_tag (message, &tags);
		if (tags != NULL) {
			if (gst_tag_list_get_uint (tags, GST_TAG_BITRATE, &bitrate) ||
			    gst_tag_list_get_uint (tags, GST_TAG_NOMINAL_BITRATE, &bitrate)) {
				priv->bitrate = (int) bitrate;
			}
			gst_tag_list_unref (tags);
		}
		break;
	}

	case GST_MESSAGE_DURATION_CHANGED: {
		gint64 duration = 0;
		if (gst_element_query_duration (priv->play->pipeline, GST_FORMAT_TIME, &duration) &&
		    duration > 0) {
			char *len_str;
			priv->len_secs = (int) (duration / GST_SECOND);
			len_str = seconds_to_full_string ((guint) priv->len_secs);
			gtk_label_set_text (GTK_LABEL (priv->length), len_str);
			g_free (len_str);
		}
		break;
	}

	default:
		break;
	}

	return TRUE;
}

/* callback for when the recording profile has been changed */
static void
profile_changed_cb (GObject *object, GSRWindow *window)
{
	GMAudioProfile *profile;
	gchar *id;
	GConfClient *client;

	g_return_if_fail (GTK_IS_COMBO_BOX (object));
	profile = gm_audio_profile_choose_get_active (GTK_WIDGET (object));
	if (profile == NULL)
		return;

	id = g_strdup (gm_audio_profile_get_id (profile));
	client = gconf_client_get_default ();
	gconf_client_set_string (client, KEY_LAST_PROFILE_ID, id, NULL);
	g_object_unref (G_OBJECT (client));
	g_free (id);
}

static GSRWindowPipeline *
make_play_pipeline (GSRWindow *window)
{
	GSRWindowPipeline *obj;
	GstElement *pipeline;
	GstElement *audio_sink = NULL;
	GstElement *video_sink;
	GstBus *bus;
	gchar *sink_str;

	pipeline = gst_element_factory_make ("playbin", "play-pipeline");
	if (pipeline == NULL) {
		show_error_dialog (GTK_WINDOW (window),
				   _("Could not create GStreamer playbin element"));
		return NULL;
	}

	sink_str = gsr_gst_gconf_get_string ("default/audiosink");
	if (sink_str != NULL && *sink_str != '\0') {
		GError *err = NULL;
		audio_sink = gst_parse_bin_from_description (sink_str, TRUE, &err);
		if (err != NULL) {
			g_error_free (err);
			if (audio_sink != NULL) {
				gst_object_unref (audio_sink);
				audio_sink = NULL;
			}
		}
	}
	g_free (sink_str);

	if (audio_sink == NULL) {
		audio_sink = gst_element_factory_make ("autoaudiosink", "audio-sink");
	}
	if (audio_sink != NULL) {
		g_object_set (G_OBJECT (pipeline), "audio-sink", audio_sink, NULL);
	}

	video_sink = gst_element_factory_make ("fakesink", "video-sink");
	if (video_sink != NULL) {
		g_object_set (G_OBJECT (pipeline), "video-sink", video_sink, NULL);
	}

	obj = g_new0 (GSRWindowPipeline, 1);
	obj->pipeline = pipeline;
	obj->sink = audio_sink;

	bus = gst_element_get_bus (pipeline);
	if (bus != NULL) {
		obj->bus_watch_id = gst_bus_add_watch (bus, play_bus_watch_cb, window);
		gst_object_unref (bus);
	}

	return obj;
}

static void
record_handle_state_changed (GSRWindow *window, GstState new_state)
{
	GSRWindowPrivate *priv = window->priv;

	switch (new_state) {
	case GST_STATE_PLAYING:
		if (priv->record_tick_id == 0) {
			priv->record_tick_id = g_timeout_add (200,
							      (GSourceFunc) record_tick_callback,
							      window);
		}
		gtk_widget_set_sensitive (priv->profile, FALSE);
		gtk_widget_set_sensitive (priv->scale, FALSE);

		CMD_SET_SENSITIVE (window, "MediaStop", "1");
		CMD_SET_SENSITIVE (window, "MediaPlay", "0");
		CMD_SET_SENSITIVE (window, "MediaRecord", "0");
		CMD_SET_SENSITIVE (window, "FileSave", "0");
		CMD_SET_SENSITIVE (window, "FileSaveAs", "0");

		bonobo_ui_component_set_status (priv->ui_component,
						_("Recording..."), NULL);
		clear_ebusy_timeout (window);
		break;

	case GST_STATE_NULL:
	case GST_STATE_READY:
		stop_record_timers (window);
		gtk_adjustment_set_value (GTK_RANGE (priv->scale)->adjustment, 0.0);
		gtk_widget_set_sensitive (priv->scale, FALSE);
		gtk_widget_set_sensitive (priv->profile, TRUE);
		/* fall through */
	case GST_STATE_PAUSED:
		CMD_SET_SENSITIVE (window, "MediaStop", "0");
		CMD_SET_SENSITIVE (window, "MediaPlay", priv->has_file ? "1" : "0");
		CMD_SET_SENSITIVE (window, "MediaRecord", "1");
		CMD_SET_SENSITIVE (window, "FileSave", priv->dirty ? "1" : "0");
		CMD_SET_SENSITIVE (window, "FileSaveAs", priv->has_file ? "1" : "0");
		bonobo_ui_component_set_status (priv->ui_component,
						_("Ready"), NULL);
		gtk_widget_set_sensitive (priv->scale, FALSE);
		break;

	default:
		break;
	}
}

static gboolean
record_bus_watch_cb (GstBus *bus, GstMessage *message, gpointer data)
{
	GSRWindow *window = GSR_WINDOW (data);
	GSRWindowPrivate *priv = window->priv;

	if (priv == NULL || priv->record == NULL)
		return FALSE;

	switch (GST_MESSAGE_TYPE (message)) {
	case GST_MESSAGE_EOS:
		stop_record_timers (window);
		gst_element_set_state (priv->record->pipeline, GST_STATE_NULL);

		g_free (priv->working_file);
		priv->working_file = g_strdup (priv->record_filename);

		g_free (priv->filename);
		priv->filename = g_strdup (priv->record_filename);

		priv->dirty = TRUE;
		priv->has_file = TRUE;

		record_handle_state_changed (window, GST_STATE_READY);
		break;

	case GST_MESSAGE_ERROR: {
		GError *error = NULL;
		gchar *debug = NULL;

		gst_message_parse_error (message, &error, &debug);
		g_free (debug);

		if (error != NULL &&
		    error->domain == GST_RESOURCE_ERROR &&
		    error->code == GST_RESOURCE_ERROR_BUSY &&
		    !is_set_ebusy_timeout (window)) {
			priv->ebusy_id = g_timeout_add (EBUSY_TRY_AGAIN,
							(GSourceFunc) handle_ebusy_error,
							window);
			CMD_SET_SENSITIVE (window, "FileSave", "0");
			CMD_SET_SENSITIVE (window, "FileSaveAs", "0");
			CMD_SET_SENSITIVE (window, "MediaPlay", "0");
			CMD_SET_SENSITIVE (window, "MediaRecord", "0");
			g_error_free (error);
			return TRUE;
		}

		clear_ebusy_timeout (window);
		if (error != NULL) {
			show_error_dialog (GTK_WINDOW (window), error->message);
			g_error_free (error);
		}
		stop_record_timers (window);
		gst_element_set_state (priv->record->pipeline, GST_STATE_NULL);
		record_handle_state_changed (window, GST_STATE_READY);
		break;
	}

	case GST_MESSAGE_STATE_CHANGED:
		if (GST_MESSAGE_SRC (message) == GST_OBJECT (priv->record->pipeline)) {
			GstState old_state, new_state;
			gst_message_parse_state_changed (message, &old_state, &new_state, NULL);
			priv->record->state = new_state;
			record_handle_state_changed (window, new_state);
		}
		break;

	case GST_MESSAGE_ELEMENT: {
		const GstStructure *s = gst_message_get_structure (message);
		if (s != NULL && gst_structure_has_name (s, "level")) {
			/* Level meter messages from GstLevel element */
		}
		break;
	}

	default:
		break;
	}

	return TRUE;
}

static GSRWindowPipeline *
make_record_pipeline (GSRWindow *window)
{
	GSRWindowPipeline *rec;
	GMAudioProfile *profile;
	gchar *source_str;
	GstElement *pipeline;
	GstElement *src = NULL;
	GstElement *conv, *resample, *level, *encoder = NULL, *sink;
	GstElement *tail;
	GstBus *bus;
	gboolean used_fallback = FALSE;

	pipeline = gst_pipeline_new ("record-pipeline");
	if (pipeline == NULL) {
		show_error_dialog (GTK_WINDOW (window),
				   _("Could not create GStreamer recording pipeline"));
		return NULL;
	}

	source_str = gsr_gst_gconf_get_string ("default/audiosrc");
	if (source_str != NULL && *source_str != '\0') {
		GError *err = NULL;
		src = gst_parse_bin_from_description (source_str, TRUE, &err);
		if (err != NULL) {
			g_error_free (err);
			if (src != NULL) {
				gst_object_unref (src);
				src = NULL;
			}
		}
	}
	g_free (source_str);

	if (src == NULL) {
		src = gst_element_factory_make ("autoaudiosrc", "src");
	}
	if (src == NULL) {
		show_error_dialog (GTK_WINDOW (window),
				   _("Could not create GStreamer audio input element"));
		gst_object_unref (pipeline);
		return NULL;
	}

	conv = gst_element_factory_make ("audioconvert", "conv");
	resample = gst_element_factory_make ("audioresample", "resample");
	level = gst_element_factory_make ("level", "level");
	sink = gst_element_factory_make ("filesink", "sink");

	if (conv == NULL || resample == NULL || sink == NULL) {
		show_error_dialog (GTK_WINDOW (window),
				   _("Could not find required GStreamer recording plugins"));
		gst_object_unref (src);
		if (conv) gst_object_unref (conv);
		if (resample) gst_object_unref (resample);
		if (level) gst_object_unref (level);
		if (sink) gst_object_unref (sink);
		gst_object_unref (pipeline);
		return NULL;
	}

	profile = gm_audio_profile_choose_get_active (window->priv->profile);
	if (profile != NULL) {
		const gchar *profile_pipe = gm_audio_profile_get_pipeline (profile);
		if (profile_pipe != NULL && *profile_pipe != '\0') {
			GError *err = NULL;
			encoder = gst_parse_bin_from_description (profile_pipe, TRUE, &err);
			if (err != NULL) {
				g_warning ("Legacy or invalid profile pipeline '%s' (%s); falling back to wavenc",
					   profile_pipe, err->message);
				g_error_free (err);
				if (encoder != NULL) {
					gst_object_unref (encoder);
					encoder = NULL;
				}
			}
		}
	}

	if (encoder == NULL) {
		encoder = gst_element_factory_make ("wavenc", "encoder");
		used_fallback = TRUE;
	}

	if (encoder == NULL) {
		show_error_dialog (GTK_WINDOW (window),
				   _("Failed to create GStreamer encoder elements - check your encoding setup"));
		gst_object_unref (src);
		gst_object_unref (conv);
		gst_object_unref (resample);
		if (level) gst_object_unref (level);
		gst_object_unref (sink);
		gst_object_unref (pipeline);
		return NULL;
	}

	gst_bin_add_many (GST_BIN (pipeline), src, conv, resample, encoder, sink, NULL);
	if (!gst_element_link_many (src, conv, resample, NULL)) {
		show_error_dialog (GTK_WINDOW (window),
				   _("Failed to link audio capture elements"));
		if (level) gst_object_unref (level);
		gst_object_unref (pipeline);
		return NULL;
	}

	tail = resample;
	if (level != NULL) {
		g_object_set (G_OBJECT (level), "post-messages", TRUE, NULL);
		gst_bin_add (GST_BIN (pipeline), level);
		if (gst_element_link (resample, level)) {
			tail = level;
		} else {
			gst_bin_remove (GST_BIN (pipeline), level);
		}
	}

	if (!gst_element_link_many (tail, encoder, sink, NULL)) {
		gboolean linked = FALSE;

		if (!used_fallback) {
			gst_bin_remove (GST_BIN (pipeline), encoder);
			encoder = gst_element_factory_make ("wavenc", "encoder");
			if (encoder != NULL) {
				gst_bin_add (GST_BIN (pipeline), encoder);
				linked = gst_element_link_many (tail, encoder, sink, NULL);
			}
		}

		if (!linked) {
			show_error_dialog (GTK_WINDOW (window),
					   _("Failed to link encoder elements with file output element - you probably selected an invalid encoder"));
			gst_object_unref (pipeline);
			return NULL;
		}
	}

	rec = g_new0 (GSRWindowPipeline, 1);
	rec->pipeline = pipeline;
	rec->src = src;
	rec->sink = sink;

	bus = gst_element_get_bus (pipeline);
	if (bus != NULL) {
		rec->bus_watch_id = gst_bus_add_watch (bus, record_bus_watch_cb, window);
		gst_object_unref (bus);
	}

	return rec;
}

static char *
calculate_format_value (GtkScale *scale,
			double value,
			GSRWindow *window)
{
	int seconds;

	if (window->priv->record && get_pipeline_state (window->priv->record) == GST_STATE_PLAYING) {
		seconds = (int) value;
		return seconds_to_string ((guint) (seconds > 0 ? seconds : 0));
	} else {
		seconds = (int) (window->priv->len_secs * (value / 100.0));
		return seconds_to_string ((guint) (seconds > 0 ? seconds : 0));
	}
}

GtkWidget *
gsr_window_new (const char *filename)
{
	GSRWindow *window;
	GtkWidget *hbox, *table, *label, *vbox;
	struct stat buf;
	char *id, *short_name;
	GConfClient *client;

	/* filename has been changed to be without extension */
	window = g_object_new (GSR_WINDOW_TYPE,
			       "location", filename,
			       NULL);

	g_free (window->priv->filename);
	window->priv->filename = g_strdup (filename);
	if (stat (filename, &buf) == 0) {
		window->priv->has_file = TRUE;
	} else {
		window->priv->has_file = FALSE;
	}

	short_name = g_path_get_basename (filename);

	window->priv->record_filename = g_strdup_printf ("%s/gsr-record-%s-%d.XXXXXX",
							 g_get_tmp_dir (), short_name, getpid ());
	window->priv->record_fd = mkstemp (window->priv->record_filename);
	if (window->priv->record_fd >= 0) {
		close (window->priv->record_fd);
		window->priv->record_fd = -1;
	}

	if (window->priv->has_file == FALSE) {
		g_free (window->priv->working_file);
		window->priv->working_file = g_strdup (window->priv->record_filename);
	} else {
		g_free (window->priv->working_file);
		window->priv->working_file = g_strdup (filename);
	}

	gtk_window_set_default_size (GTK_WINDOW (window), 512, 200);
	hbox = gtk_hbox_new (FALSE, 6);
	gtk_widget_show (hbox);
	gtk_box_pack_start (GTK_BOX (window->priv->main_vbox), hbox, FALSE, FALSE, 0);

	window->priv->scale = gtk_hscale_new (GTK_ADJUSTMENT (gtk_adjustment_new (0, 0, 100, 1, 1, 0)));
	window->priv->seek_in_progress = FALSE;
	g_signal_connect (G_OBJECT (window->priv->scale), "format-value",
			  G_CALLBACK (calculate_format_value), window);
	g_signal_connect (G_OBJECT (window->priv->scale), "button_press_event",
			  G_CALLBACK (seek_started), window);
	g_signal_connect (G_OBJECT (window->priv->scale), "button_release_event",
			  G_CALLBACK (seek_to), window);

	gtk_scale_set_value_pos (GTK_SCALE (window->priv->scale), GTK_POS_BOTTOM);
	/* We can't seek until we find out the length */
	gtk_widget_set_sensitive (window->priv->scale, FALSE);

	gtk_widget_show (window->priv->scale);
	gtk_box_pack_start (GTK_BOX (window->priv->main_vbox), window->priv->scale, TRUE, TRUE, 0);

	vbox = gtk_vbox_new (FALSE, 7);
	gtk_box_pack_start (GTK_BOX (window->priv->main_vbox), vbox, TRUE, TRUE, 0);

	hbox = gtk_hbox_new (FALSE, 2);
	gtk_box_pack_start (GTK_BOX (vbox), hbox, TRUE, TRUE, 0);

	label = gtk_label_new (_("Record as"));
	gtk_misc_set_alignment (GTK_MISC (label), 0, 0.5);
	gtk_box_pack_start (GTK_BOX (hbox), label, FALSE, FALSE, 0);
	window->priv->profile = gm_audio_profile_choose_new ();
	gtk_box_pack_start (GTK_BOX (hbox), window->priv->profile,
			    FALSE, FALSE, 0);
	gtk_widget_show (window->priv->profile);
	client = gconf_client_get_default ();
	id = gconf_client_get_string (client, KEY_LAST_PROFILE_ID, NULL);
	if (id)
		gm_audio_profile_choose_set_active (window->priv->profile, id);

	g_free (id);
	g_object_unref (client);
	g_signal_connect (G_OBJECT (window->priv->profile), "changed",
			  G_CALLBACK (profile_changed_cb), window);

	label = gtk_label_new (_("File information"));
	gtk_misc_set_alignment (GTK_MISC (label), 0, 0.5);

	gtk_box_pack_start (GTK_BOX (vbox), label, FALSE, FALSE, 0);

	hbox = gtk_hbox_new (FALSE, 0);
	gtk_box_pack_start (GTK_BOX (vbox), hbox, TRUE, TRUE, 0);

	label = gtk_label_new ("    ");
	gtk_box_pack_start (GTK_BOX (hbox), label, FALSE, FALSE, 0);

	table = gtk_table_new (2, 2, FALSE);
	gtk_table_set_col_spacings (GTK_TABLE (table), 12);
	gtk_box_pack_start (GTK_BOX (hbox), table, TRUE, TRUE, 0);

	label = gtk_label_new (_("Filename:"));
	gtk_misc_set_alignment (GTK_MISC (label), 0, 0);
	gtk_table_attach (GTK_TABLE (table), label,
			  0, 1, 0, 1,
			  GTK_FILL, GTK_FILL, 0, 0);

	window->priv->name = gtk_label_new (short_name ? short_name : _("<none>"));
	g_free (short_name);
	gtk_label_set_selectable (GTK_LABEL (window->priv->name), TRUE);
	gtk_label_set_line_wrap (GTK_LABEL (window->priv->name), TRUE);
	gtk_misc_set_alignment (GTK_MISC (window->priv->name), 0, 0.5);
	gtk_table_attach (GTK_TABLE (table), window->priv->name,
			  1, 2, 0, 1,
			  GTK_FILL, GTK_FILL,
			  0, 0);

	label = gtk_label_new (_("Length:"));
	gtk_misc_set_alignment (GTK_MISC (label), 0, 0.5);
	gtk_table_attach (GTK_TABLE (table), label,
			  0, 1, 1, 2,
			  GTK_FILL, 0, 0, 0);

	window->priv->length = gtk_label_new ("");
	gtk_label_set_selectable (GTK_LABEL (window->priv->length), TRUE);
	gtk_misc_set_alignment (GTK_MISC (window->priv->length), 0, 0.5);
	gtk_table_attach (GTK_TABLE (table), window->priv->length,
			  1, 2, 1, 2,
			  GTK_FILL, GTK_FILL,
			  0, 0);

	gtk_widget_show_all (window->priv->main_vbox);
	return GTK_WIDGET (window);
}

static void
gsr_window_init (GSRWindow *window)
{
	GSRWindowPrivate *priv;

	window->priv = g_new0 (GSRWindowPrivate, 1);
	priv = window->priv;

	priv->ui_container = bonobo_ui_container_new ();
	bonobo_window_construct (BONOBO_WINDOW (window),
				 priv->ui_container, "Gnome-Sound-Recorder", NULL);

	priv->ev = gtk_event_box_new ();
	gtk_widget_show (priv->ev);

	priv->main_vbox = gtk_vbox_new (FALSE, 6);
	gtk_container_set_border_width (GTK_CONTAINER (priv->main_vbox), 6);
	gtk_widget_show (priv->main_vbox);
	gtk_container_add (GTK_CONTAINER (priv->ev), priv->main_vbox);

	bonobo_window_set_contents (BONOBO_WINDOW (window), priv->ev);

	priv->ui_component = bonobo_ui_component_new ("Gnome-Sound-Recorder");
	bonobo_ui_component_set_container (priv->ui_component,
					   bonobo_object_corba_objref (BONOBO_OBJECT (priv->ui_container)),
					   NULL);

	bonobo_ui_component_freeze (priv->ui_component, NULL);
	bonobo_ui_util_set_ui (priv->ui_component, GSR_DATADIR,
			       "ui/gsr.xml", "Gnome-Sound-Recorder", NULL);
	bonobo_ui_engine_config_set_path (bonobo_window_get_ui_engine (BONOBO_WINDOW (window)),
					  KEY_KVPS);
	bonobo_ui_component_set_status (priv->ui_component, _("Ready"), NULL);

	gsr_menu_setup (window);
	bonobo_ui_component_thaw (priv->ui_component, NULL);

	/* Make the pipelines */
	priv->play = NULL;
	priv->record = NULL;

	priv->record_fd = -1;
	priv->len_secs = 0;
	priv->get_length_attempts = 16;
	priv->dirty = FALSE;
}

static void
gsr_window_class_init (GSRWindowClass *klass)
{
	GObjectClass *object_class;

	object_class = G_OBJECT_CLASS (klass);

	object_class->finalize = gsr_window_finalize;
	object_class->set_property = gsr_window_set_property;
	object_class->get_property = gsr_window_get_property;

	g_object_class_install_property (object_class,
					 PROP_LOCATION,
					 g_param_spec_string ("location",
							      "Location",
							      "",
	/* Translator comment: default trackname is 'untitled', which
	 * has as effect that the user cannot save to this file. The
	 * 'save' action will open the save-as dialog instead to give
	 * a proper filename. See gnome-record.c:94. */
							      _("Untitled"),
							      G_PARAM_READWRITE));
}

static void
gsr_window_set_property (GObject      *object,
			 guint         prop_id,
			 const GValue *value,
			 GParamSpec   *pspec)
{
	GSRWindow *window;
	GSRWindowPrivate *priv;
	struct stat buf;
	char *title, *short_name;
	const char *loc;

	window = GSR_WINDOW (object);
	priv = window->priv;

	switch (prop_id) {
	case PROP_LOCATION:
		loc = g_value_get_string (value);
		if (loc == NULL)
			return;

		if (priv->filename != NULL) {
			if (strcmp (loc, priv->filename) == 0) {
				return;
			}
		}

		g_free (priv->filename);
		g_free (priv->working_file);

		priv->filename = g_strdup (loc);
		priv->working_file = g_strdup (priv->filename);
		priv->len_secs = 0;

		short_name = g_path_get_basename (priv->filename);
		if (stat (priv->filename, &buf) == 0) {
			window->priv->has_file = TRUE;
		} else {
			window->priv->has_file = FALSE;
		}

		if (priv->name != NULL) {
			gtk_label_set_text (GTK_LABEL (priv->name), short_name);
		}

		title = g_strdup_printf ("%s - Sound Recorder", short_name);
		gtk_window_set_title (GTK_WINDOW (window), title);
		g_free (title);
		g_free (short_name);

		CMD_SET_SENSITIVE (window, "MediaPlay", window->priv->has_file ? "1" : "0");
		CMD_SET_SENSITIVE (window, "MediaStop", "0");
		CMD_SET_SENSITIVE (window, "MediaRecord", "1");
		CMD_SET_SENSITIVE (window, "FileSaveAs", window->priv->has_file ? "1" : "0");
		break;
	default:
		break;
	}
}

static void
gsr_window_get_property (GObject    *object,
			 guint       prop_id,
			 GValue     *value,
			 GParamSpec *pspec)
{
	switch (prop_id) {
	case PROP_LOCATION:
		g_value_set_string (value, GSR_WINDOW (object)->priv->filename);
		break;

	default:
		break;
	}
}

static void
gsr_window_finalize (GObject *object)
{
	GSRWindow *window;
	GSRWindowPrivate *priv;

	window = GSR_WINDOW (object);
	priv = window->priv;

	if (priv == NULL) {
		return;
	}

	stop_play_timers (window);
	stop_record_timers (window);
	clear_ebusy_timeout (window);
	g_idle_remove_by_data (window);

	if (priv->play != NULL) {
		shutdown_pipeline (priv->play);
		g_free (priv->play);
		priv->play = NULL;
	}

	if (priv->record != NULL) {
		shutdown_pipeline (priv->record);
		g_free (priv->record);
		priv->record = NULL;
	}

	if (priv->record_filename != NULL) {
		unlink (priv->record_filename);
		g_free (priv->record_filename);
	}

	g_free (priv->extension);
	g_free (priv->working_file);
	g_free (priv->filename);
	g_free (priv);
	window->priv = NULL;

	G_OBJECT_CLASS (gsr_window_parent_class)->finalize (object);
}
