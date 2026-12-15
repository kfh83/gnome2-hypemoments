/* GNOME Volume Control
 * Copyright (C) 2003-2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * element.c: widget representation of a single mixer element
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
#include "keys.h"
#include "preferences.h"
#include "track.h"

static void	gnome_volume_control_element_dispose	(GObject *object);

static void	cb_gconf			(GConfClient     *client,
						 guint            connection_id,
						 GConfEntry      *entry,
						 gpointer         data);
static void	cb_tracks_changed		(PulseMixer      *mixer,
						 gpointer         data);
static void	rebuild_pages			(GnomeVolumeControlElement *el);

G_DEFINE_TYPE (GnomeVolumeControlElement, gnome_volume_control_element, GTK_TYPE_NOTEBOOK)

static void
gnome_volume_control_element_class_init (GnomeVolumeControlElementClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->dispose = gnome_volume_control_element_dispose;
}

static void
gnome_volume_control_element_init (GnomeVolumeControlElement *el)
{
  el->client = NULL;
  el->gconf_notify_id = 0;
  el->mixer = NULL;
  el->appbar = NULL;
  el->tracks = NULL;
  el->tracks_changed_id = 0;
}

GtkWidget *
gnome_volume_control_element_new (PulseMixer  *mixer,
				  GConfClient *client,
				  GnomeAppBar *appbar)
{
  GnomeVolumeControlElement *el;

  g_return_val_if_fail (PULSE_IS_MIXER (mixer), NULL);

  /* element */
  el = g_object_new (GNOME_VOLUME_CONTROL_TYPE_ELEMENT, NULL);
  el->client = g_object_ref (client);
  el->appbar = appbar;

  gconf_client_add_dir (el->client, GNOME_VOLUME_CONTROL_KEY_DIR,
			GCONF_CLIENT_PRELOAD_RECURSIVE, NULL);
  el->gconf_notify_id = gconf_client_notify_add (el->client,
						 GNOME_VOLUME_CONTROL_KEY_DIR,
						 cb_gconf, el, NULL, NULL);

  gnome_volume_control_element_change (el, mixer);

  return GTK_WIDGET (el);
}

static void
clear_tracks (GnomeVolumeControlElement *el)
{
  if (el->tracks) {
    g_list_free_full (el->tracks, (GDestroyNotify) gnome_volume_control_track_free);
    el->tracks = NULL;
  }
}

static void
gnome_volume_control_element_dispose (GObject *object)
{
  GnomeVolumeControlElement *el = GNOME_VOLUME_CONTROL_ELEMENT (object);

  if (el->client && el->gconf_notify_id != 0) {
    gconf_client_notify_remove (el->client, el->gconf_notify_id);
    el->gconf_notify_id = 0;
  }

  if (el->mixer && el->tracks_changed_id != 0) {
    g_signal_handler_disconnect (el->mixer, el->tracks_changed_id);
    el->tracks_changed_id = 0;
  }

  clear_tracks (el);

  g_clear_object (&el->client);
  g_clear_object (&el->mixer);

  G_OBJECT_CLASS (gnome_volume_control_element_parent_class)->dispose (object);
}

/*
 * Checks if we want to show the track by default ("whitelist").
 * PulseAudio sinks and sources represent real audio devices rather than
 * dozens of low-level hardware controls, so they are shown by default
 * unless explicitly hidden via GConf.
 */

gboolean
gnome_volume_control_element_whitelist (PulseMixerTrack *track,
					gvc_whitelist   *list)
{
  g_return_val_if_fail (PULSE_IS_MIXER_TRACK (track), FALSE);

  if (track->flags & (PULSE_MIXER_TRACK_OUTPUT | PULSE_MIXER_TRACK_INPUT))
    return TRUE;

  if (list && track->label) {
    gint i, pos;

    for (i = 0; list[i].label != NULL; i++) {
      gchar *label_l;

      if (list[i].done)
        continue;

      label_l = g_strdup (track->label);
      for (pos = 0; label_l[pos] != '\0'; pos++)
        label_l[pos] = g_ascii_tolower (label_l[pos]);

      if (g_strrstr (label_l, list[i].label) != NULL) {
        list[i].done = TRUE;
        g_free (label_l);
        return TRUE;
      }
      g_free (label_l);
    }
  }

  return FALSE;
}

/*
 * Hide/show notebook page.
 */

static gint
get_page_num (PulseMixerTrack *track)
{
  if (PULSE_IS_MIXER_OPTIONS (track))
    return 3;
  else if (track->num_channels == 0)
    return 2;
  else if (track->flags & PULSE_MIXER_TRACK_INPUT)
    return 1;
  else
    return 0;
}

static void
update_tab_visibility (GnomeVolumeControlElement *el, gint page)
{
  GList *item;
  gboolean visible = FALSE;
  GtkWidget *t;

  for (item = el->tracks; item != NULL; item = item->next) {
    GnomeVolumeControlTrack *trkw = item->data;

    if (get_page_num (trkw->track) == page && trkw->visible) {
      visible = TRUE;
      break;
    }
  }

  t = gtk_notebook_get_nth_page (GTK_NOTEBOOK (el), page);
  if (t != NULL) {
    if (visible)
      gtk_widget_show (t);
    else
      gtk_widget_hide (t);
  }
}

static const gchar *
get_track_key_id (PulseMixerTrack *track)
{
  if (track->name && track->name[0] != '\0')
    return track->name;
  return track->label ? track->label : "";
}

static void
rebuild_pages (GnomeVolumeControlElement *el)
{
  struct {
    const gchar *label;
    GtkWidget *page;
    gboolean use;
    gboolean has_visible;
    gint pos, height, width;
    GnomeVolumeControlTrack * (* get_track_widget) (GtkTable        *table,
						    gint             tab_pos,
						    PulseMixer      *mixer,
						    PulseMixerTrack *track,
						    GtkWidget       *left_sep,
						    GtkWidget       *right_sep,
						    GnomeAppBar     *appbar);
  } content[4] = {
    { _("Playback"), NULL, FALSE, FALSE, 0, 5, 1,
      gnome_volume_control_track_add_playback },
    { _("Capture"),  NULL, FALSE, FALSE, 0, 5, 1,
      gnome_volume_control_track_add_capture },
    { _("Switches"), NULL, FALSE, FALSE, 0, 1, 3,
      gnome_volume_control_track_add_switch },
    { _("Options"),  NULL, FALSE, FALSE, 0, 1, 3,
      gnome_volume_control_track_add_option }
  };
  gvc_whitelist list[] = whitelist_init_list;
  const GList *tracks;
  const GList *item;
  gint i;

  /* clear old tracks and notebook pages */
  clear_tracks (el);
  while (gtk_notebook_get_n_pages (GTK_NOTEBOOK (el)) > 0) {
    gtk_notebook_remove_page (GTK_NOTEBOOK (el), 0);
  }

  if (!el->mixer)
    return;

  tracks = pulse_mixer_list_tracks (el->mixer);
  if (tracks == NULL) {
    GtkWidget *align, *msg_label;
    const gchar *msg;

    if (!pulse_mixer_is_connected (el->mixer)) {
      msg = _("Unable to connect to PulseAudio sound server.\n"
	      "Waiting for sound server to become available...");
    } else {
      msg = _("No volume control devices found.");
    }

    gtk_notebook_set_show_tabs (GTK_NOTEBOOK (el), FALSE);
    align = gtk_alignment_new (0.5, 0.5, 0.0, 0.0);
    gtk_container_set_border_width (GTK_CONTAINER (align), 18);
    msg_label = gtk_label_new (msg);
    gtk_label_set_justify (GTK_LABEL (msg_label), GTK_JUSTIFY_CENTER);
    gtk_container_add (GTK_CONTAINER (align), msg_label);
    gtk_widget_show (msg_label);
    gtk_widget_show (align);
    gtk_notebook_append_page (GTK_NOTEBOOK (el), align, NULL);
    return;
  }

  gtk_notebook_set_show_tabs (GTK_NOTEBOOK (el), TRUE);

  /* content pages */
  for (i = 0; i < 4; i++) {
    content[i].page = gtk_table_new (content[i].width, content[i].height, FALSE);
    gtk_container_set_border_width (GTK_CONTAINER (content[i].page), 6);
    if (i >= 2)
      gtk_table_set_row_spacings (GTK_TABLE (content[i].page), 6);
    gtk_table_set_col_spacings (GTK_TABLE (content[i].page), 6);
  }

  /* add tracks */
  for (item = tracks; item != NULL; item = item->next) {
    PulseMixerTrack *track = PULSE_MIXER_TRACK (item->data);
    GnomeVolumeControlTrack *trkw;
    GtkWidget *sep = NULL;
    gchar *key;
    GConfValue *value;
    gboolean active;

    i = get_page_num (track);

    /* visible? */
    active = gnome_volume_control_element_whitelist (track, list);
    key = get_gconf_key (el->mixer, get_track_key_id (track));
    value = gconf_client_get (el->client, key, NULL);
    if (value != NULL) {
      if (value->type == GCONF_VALUE_BOOL)
        active = gconf_value_get_bool (value);
      gconf_value_free (value);
    }
    g_free (key);

    /* separator before every track after the first on this page */
    if (content[i].use) {
      if (i == 3)
        sep = gtk_hseparator_new ();
      else if (i < 2)
        sep = gtk_vseparator_new ();

      if (sep != NULL) {
        if (i >= 2) {
          gtk_table_attach (GTK_TABLE (content[i].page), sep,
			    0, 3, content[i].pos, content[i].pos + 1,
			    GTK_EXPAND | GTK_FILL, 0, 0, 0);
        } else {
          gtk_table_attach (GTK_TABLE (content[i].page), sep,
			    content[i].pos, content[i].pos + 1, 0, 6,
			    0, GTK_EXPAND | GTK_FILL, 0, 0);
        }
        if (active && content[i].has_visible)
          gtk_widget_show (sep);
        content[i].pos++;
      }
    }

    /* widget */
    trkw = content[i].get_track_widget (GTK_TABLE (content[i].page),
					content[i].pos++, el->mixer, track,
					sep, NULL, el->appbar);
    gnome_volume_control_track_show (trkw, active);
    el->tracks = g_list_append (el->tracks, trkw);

    content[i].use = TRUE;
    if (active)
      content[i].has_visible = TRUE;
  }

  /* build notebook pages */
  for (i = 0; i < 4; i++) {
    GtkWidget *label, *view, *viewport;
    GtkAdjustment *hadjustment, *vadjustment;

    /* viewport for lots of tracks */
    view = gtk_scrolled_window_new (NULL, NULL);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (view),
				    i >= 2 ? GTK_POLICY_NEVER :
					     GTK_POLICY_AUTOMATIC,
				    i >= 2 ? GTK_POLICY_AUTOMATIC :
					     GTK_POLICY_NEVER);

    hadjustment = gtk_scrolled_window_get_hadjustment (GTK_SCROLLED_WINDOW (view));
    vadjustment = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (view));
    viewport = gtk_viewport_new (hadjustment, vadjustment);
    gtk_viewport_set_shadow_type (GTK_VIEWPORT (viewport), GTK_SHADOW_NONE);

    gtk_container_add (GTK_CONTAINER (viewport), content[i].page);
    gtk_container_add (GTK_CONTAINER (view), viewport);

    label = gtk_label_new (content[i].label);
    gtk_notebook_append_page (GTK_NOTEBOOK (el), view, label);
    gtk_widget_show (content[i].page);
    gtk_widget_show (viewport);
    gtk_widget_show (view);
    gtk_widget_show (label);

    update_tab_visibility (el, i);
  }

  /* refresh fix */
  for (i = gtk_notebook_get_n_pages (GTK_NOTEBOOK (el)) - 1;
       i >= 0; i--) {
    gtk_notebook_set_current_page (GTK_NOTEBOOK (el), i);
  }
}

static void
cb_tracks_changed (PulseMixer *mixer,
		   gpointer    data)
{
  GnomeVolumeControlElement *el = GNOME_VOLUME_CONTROL_ELEMENT (data);

  rebuild_pages (el);
}

/*
 * Change the mixer element. Basically recreates this object internally.
 */

void
gnome_volume_control_element_change (GnomeVolumeControlElement *el,
				     PulseMixer                *mixer)
{
  g_return_if_fail (GNOME_VOLUME_CONTROL_IS_ELEMENT (el));
  g_return_if_fail (PULSE_IS_MIXER (mixer));

  if (el->mixer && el->tracks_changed_id != 0) {
    g_signal_handler_disconnect (el->mixer, el->tracks_changed_id);
    el->tracks_changed_id = 0;
  }

  g_object_ref (mixer);
  g_clear_object (&el->mixer);
  el->mixer = mixer;

  el->tracks_changed_id = g_signal_connect (el->mixer, "tracks-changed",
					    G_CALLBACK (cb_tracks_changed), el);

  rebuild_pages (el);
}

/*
 * GConf callback.
 */

static void
cb_gconf (GConfClient *client,
	  guint        connection_id,
	  GConfEntry  *entry,
	  gpointer     data)
{
  GnomeVolumeControlElement *el = GNOME_VOLUME_CONTROL_ELEMENT (data);
  const gchar *entry_key;
  gchar *keybase;

  if (!el->mixer || !el->tracks || !entry)
    return;

  entry_key = gconf_entry_get_key (entry);
  if (!entry_key)
    return;

  keybase = get_gconf_key (el->mixer, "");

  if (strncmp (entry_key, keybase, strlen (keybase)) == 0) {
    GList *item;

    for (item = el->tracks; item != NULL; item = item->next) {
      GnomeVolumeControlTrack *trkw = item->data;
      PulseMixerTrack *track = trkw->track;
      gchar *key = get_gconf_key (el->mixer, get_track_key_id (track));

      if (strcmp (entry_key, key) == 0) {
        GConfValue *value = gconf_entry_get_value (entry);
        gboolean have_active = FALSE;
        gboolean active = TRUE;

        if (value == NULL) {
          /* Key was unset: revert to default visibility. */
          gvc_whitelist list[] = whitelist_init_list;
          active = gnome_volume_control_element_whitelist (track, list);
          have_active = TRUE;
        } else if (value->type == GCONF_VALUE_BOOL) {
          active = gconf_value_get_bool (value);
          have_active = TRUE;
        }

        if (have_active) {
          gboolean first[4] = { TRUE, TRUE, TRUE, TRUE };
          gint page = get_page_num (track);
          GList *sep_item;

          gnome_volume_control_track_show (trkw, active);

          /* update separators */
          for (sep_item = el->tracks; sep_item != NULL; sep_item = sep_item->next) {
            GnomeVolumeControlTrack *sep_trkw = sep_item->data;
            gint n = get_page_num (sep_trkw->track);

            if (sep_trkw->visible && !first[n]) {
              if (sep_trkw->left_separator)
                gtk_widget_show (sep_trkw->left_separator);
            } else {
              if (sep_trkw->left_separator)
                gtk_widget_hide (sep_trkw->left_separator);
            }

            if (sep_trkw->visible && first[n])
              first[n] = FALSE;
          }

          update_tab_visibility (el, page);
        }

        g_free (key);
        break;
      }

      g_free (key);
    }
  }

  g_free (keybase);
}
