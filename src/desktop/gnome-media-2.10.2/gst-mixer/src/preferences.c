/* GNOME Volume Control
 * Copyright (C) 2003-2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * preferences.c: preferences screen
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
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <string.h>
#include <gnome.h>
#include <gtk/gtk.h>

#include "element.h"
#include "preferences.h"
#include "keys.h"
#include "track.h"

enum {
  COL_ACTIVE,
  COL_LABEL,
  COL_TRACK,
  NUM_COLS
};

static void	gnome_volume_control_preferences_dispose	(GObject   *object);
static void	gnome_volume_control_preferences_response	(GtkDialog *dialog,
								 gint       response_id);

static void	cb_toggle		(GtkCellRendererToggle *cell,
					 gchar                 *path_str,
					 gpointer               data);
static void	cb_tracks_changed	(PulseMixer            *mixer,
					 gpointer               data);
static void	populate_tracks		(GnomeVolumeControlPreferences *prefs);

G_DEFINE_TYPE (GnomeVolumeControlPreferences, gnome_volume_control_preferences, GTK_TYPE_DIALOG)

static void
gnome_volume_control_preferences_class_init (GnomeVolumeControlPreferencesClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GtkDialogClass *gtkdialog_class = GTK_DIALOG_CLASS (klass);

  gobject_class->dispose = gnome_volume_control_preferences_dispose;
  gtkdialog_class->response = gnome_volume_control_preferences_response;
}

static void
gnome_volume_control_preferences_init (GnomeVolumeControlPreferences *prefs)
{
  GtkWidget *box, *label, *view;
  GtkListStore *store;
  GtkTreeSelection *sel;
  GtkTreeViewColumn *col;
  GtkCellRenderer *render;

  prefs->client = NULL;
  prefs->mixer = NULL;
  prefs->tracks_changed_id = 0;

  /* make window look cute */
  gtk_window_set_title (GTK_WINDOW (prefs), _("Volume Control Preferences"));
  gtk_dialog_set_has_separator (GTK_DIALOG (prefs), FALSE);
  gtk_container_set_border_width (GTK_CONTAINER (prefs), 5);
  gtk_box_set_spacing (GTK_BOX (GTK_DIALOG (prefs)->vbox), 2);
  gtk_dialog_add_buttons (GTK_DIALOG (prefs),
			  GTK_STOCK_CLOSE, GTK_RESPONSE_CLOSE,
			  NULL);

  /* add a treeview for all the properties */
  box = gtk_vbox_new (FALSE, 6);
  gtk_container_set_border_width (GTK_CONTAINER (box), 5);

  label = gtk_label_new_with_mnemonic (_("_Select tracks to be visible:"));
  gtk_misc_set_alignment (GTK_MISC (label), 0.0, 0.5);
  gtk_box_pack_start (GTK_BOX (box), label, FALSE, FALSE, 0);
  gtk_widget_show (label);

  store = gtk_list_store_new (NUM_COLS, G_TYPE_BOOLEAN,
			      G_TYPE_STRING, G_TYPE_OBJECT);
  prefs->treeview = gtk_tree_view_new_with_model (GTK_TREE_MODEL (store));
  g_object_unref (store);
  gtk_tree_view_set_headers_visible (GTK_TREE_VIEW (prefs->treeview), FALSE);
  gtk_label_set_mnemonic_widget (GTK_LABEL (label), GTK_WIDGET (prefs->treeview));

  /* viewport for lots of tracks */
  view = gtk_scrolled_window_new (NULL, NULL);
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (view),
				  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (view),
				       GTK_SHADOW_IN);
  gtk_widget_set_size_request (view, -1, 150);

  gtk_container_add (GTK_CONTAINER (view), prefs->treeview);
  gtk_box_pack_start (GTK_BOX (box), view, TRUE, TRUE, 0);

  gtk_widget_show (prefs->treeview);
  gtk_widget_show (view);

  /* treeview internals */
  sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (prefs->treeview));
  gtk_tree_selection_set_mode (sel, GTK_SELECTION_NONE);

  render = gtk_cell_renderer_toggle_new ();
  g_signal_connect (render, "toggled",
		    G_CALLBACK (cb_toggle), prefs);
  col = gtk_tree_view_column_new_with_attributes ("Active", render,
						  "active", COL_ACTIVE,
						  NULL);
  gtk_tree_view_column_set_clickable (col, TRUE);
  gtk_tree_view_append_column (GTK_TREE_VIEW (prefs->treeview), col);

  render = gtk_cell_renderer_text_new ();
  col = gtk_tree_view_column_new_with_attributes ("Track name", render,
						  "text", COL_LABEL,
						  NULL);
  gtk_tree_view_append_column (GTK_TREE_VIEW (prefs->treeview), col);

  gtk_tree_view_set_search_column (GTK_TREE_VIEW (prefs->treeview), COL_LABEL);

  /* and show */
  gtk_box_pack_start (GTK_BOX (GTK_DIALOG (prefs)->vbox), box,
		      TRUE, TRUE, 0);
  gtk_widget_show (box);
}

GtkWidget *
gnome_volume_control_preferences_new (PulseMixer  *mixer,
				      GConfClient *client)
{
  GnomeVolumeControlPreferences *prefs;

  g_return_val_if_fail (PULSE_IS_MIXER (mixer), NULL);

  prefs = g_object_new (GNOME_VOLUME_CONTROL_TYPE_PREFERENCES, NULL);
  prefs->client = g_object_ref (client);

  gnome_volume_control_preferences_change (prefs, mixer);

  return GTK_WIDGET (prefs);
}

static void
gnome_volume_control_preferences_dispose (GObject *object)
{
  GnomeVolumeControlPreferences *prefs = GNOME_VOLUME_CONTROL_PREFERENCES (object);

  if (prefs->mixer && prefs->tracks_changed_id != 0) {
    g_signal_handler_disconnect (prefs->mixer, prefs->tracks_changed_id);
    prefs->tracks_changed_id = 0;
  }

  g_clear_object (&prefs->client);
  g_clear_object (&prefs->mixer);

  G_OBJECT_CLASS (gnome_volume_control_preferences_parent_class)->dispose (object);
}

static void
gnome_volume_control_preferences_response (GtkDialog *dialog,
					   gint       response_id)
{
  switch (response_id) {
    case GTK_RESPONSE_CLOSE:
      gtk_widget_destroy (GTK_WIDGET (dialog));
      break;

    default:
      break;
  }

  if (GTK_DIALOG_CLASS (gnome_volume_control_preferences_parent_class)->response)
    GTK_DIALOG_CLASS (gnome_volume_control_preferences_parent_class)->response (dialog, response_id);
}

/*
 * Hide non-alphanumeric characters, for saving in gconf.
 */

gchar *
get_gconf_key (PulseMixer  *mixer,
	       const gchar *track_id)
{
  const gchar *dev = g_object_get_data (G_OBJECT (mixer),
					"gnome-volume-control-name");
  GString *str;
  gsize dev_start, track_start;
  gsize i;

  if (!dev || dev[0] == '\0')
    dev = "PulseAudio";

  str = g_string_new (GNOME_VOLUME_CONTROL_KEY_DIR "/");
  dev_start = str->len;
  for (i = 0; dev[i] != '\0'; i++) {
    if (g_ascii_isalnum (dev[i]))
      g_string_append_c (str, dev[i]);
  }
  if (str->len == dev_start)
    g_string_append (str, "default");

  g_string_append_c (str, '/');

  if (track_id && track_id[0] != '\0') {
    track_start = str->len;
    for (i = 0; track_id[i] != '\0'; i++) {
      if (g_ascii_isalnum (track_id[i]))
        g_string_append_c (str, track_id[i]);
    }
    if (str->len == track_start)
      g_string_append (str, "track");
  }

  return g_string_free (str, FALSE);
}

static gboolean
has_duplicate_label (const GList *tracks, PulseMixerTrack *target)
{
  const GList *item;

  for (item = tracks; item != NULL; item = item->next) {
    PulseMixerTrack *other = PULSE_MIXER_TRACK (item->data);

    if (other != target && g_strcmp0 (other->label, target->label) == 0)
      return TRUE;
  }

  return FALSE;
}

static void
populate_tracks (GnomeVolumeControlPreferences *prefs)
{
  GtkTreeIter iter;
  GtkListStore *store;
  const GList *tracks;
  const GList *item;
  gvc_whitelist list[] = whitelist_init_list;

  if (!prefs->treeview)
    return;

  store = GTK_LIST_STORE (gtk_tree_view_get_model (GTK_TREE_VIEW (prefs->treeview)));
  gtk_list_store_clear (store);

  if (!prefs->mixer)
    return;

  tracks = pulse_mixer_list_tracks (prefs->mixer);
  for (item = tracks; item != NULL; item = item->next) {
    PulseMixerTrack *track = PULSE_MIXER_TRACK (item->data);
    const gchar *key_id = (track->name && track->name[0] != '\0') ? track->name : track->label;
    gchar *key = get_gconf_key (prefs->mixer, key_id);
    GConfValue *value;
    gboolean active = gnome_volume_control_element_whitelist (track, list);
    gchar *display_label;

    value = gconf_client_get (prefs->client, key, NULL);
    if (value != NULL) {
      if (value->type == GCONF_VALUE_BOOL)
        active = gconf_value_get_bool (value);
      gconf_value_free (value);
    }
    g_free (key);

    if (has_duplicate_label (tracks, track)) {
      const gchar *kind = (track->flags & PULSE_MIXER_TRACK_INPUT)
                          ? _("Capture") : _("Playback");
      display_label = g_strdup_printf ("%s (%s)",
				       track->label ? track->label : "",
				       kind);
    } else {
      display_label = g_strdup (track->label ? track->label : "");
    }

    gtk_list_store_append (store, &iter);
    gtk_list_store_set (store, &iter,
			COL_ACTIVE, active,
			COL_LABEL, display_label,
			COL_TRACK, track,
			-1);
    g_free (display_label);
  }
}

static void
cb_tracks_changed (PulseMixer *mixer,
		   gpointer    data)
{
  GnomeVolumeControlPreferences *prefs = GNOME_VOLUME_CONTROL_PREFERENCES (data);

  populate_tracks (prefs);
}

/*
 * Change the mixer element. Basically recreates this object internally.
 */

void
gnome_volume_control_preferences_change (GnomeVolumeControlPreferences *prefs,
					 PulseMixer                    *mixer)
{
  g_return_if_fail (GNOME_VOLUME_CONTROL_IS_PREFERENCES (prefs));
  g_return_if_fail (PULSE_IS_MIXER (mixer));

  if (prefs->mixer && prefs->tracks_changed_id != 0) {
    g_signal_handler_disconnect (prefs->mixer, prefs->tracks_changed_id);
    prefs->tracks_changed_id = 0;
  }

  g_object_ref (mixer);
  g_clear_object (&prefs->mixer);
  prefs->mixer = mixer;

  prefs->tracks_changed_id = g_signal_connect (prefs->mixer, "tracks-changed",
					       G_CALLBACK (cb_tracks_changed), prefs);

  populate_tracks (prefs);
}

/*
 * Callback if something is toggled.
 */

static void
cb_toggle (GtkCellRendererToggle *cell,
	   gchar                 *path_str,
	   gpointer               data)
{
  GnomeVolumeControlPreferences *prefs = data;
  GtkTreeModel *model = gtk_tree_view_get_model (GTK_TREE_VIEW (prefs->treeview));
  GtkTreePath *path = gtk_tree_path_new_from_string (path_str);
  GtkTreeIter iter;
  gboolean active;
  GConfValue *value;
  gchar *key;
  PulseMixerTrack *track = NULL;

  if (!gtk_tree_model_get_iter (model, &iter, path)) {
    gtk_tree_path_free (path);
    return;
  }
  gtk_tree_path_free (path);

  gtk_tree_model_get (model, &iter,
		      COL_ACTIVE, &active,
		      COL_TRACK, &track,
		      -1);
  if (!track)
    return;

  active = !active;
  gtk_list_store_set (GTK_LIST_STORE (model), &iter,
		      COL_ACTIVE, active,
		      -1);

  key = get_gconf_key (prefs->mixer,
		       (track->name && track->name[0] != '\0') ? track->name : track->label);
  value = gconf_value_new (GCONF_VALUE_BOOL);
  gconf_value_set_bool (value, active);
  gconf_client_set (prefs->client, key, value, NULL);
  gconf_value_free (value);
  g_free (key);
  g_object_unref (track);
}
