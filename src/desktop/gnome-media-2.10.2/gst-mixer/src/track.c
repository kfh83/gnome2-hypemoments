/* GNOME Volume Control
 * Copyright (C) 2003-2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * track.c: layout of a single mixer track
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

#include "button.h"
#include "stock.h"
#include "track.h"
#include "volume.h"

static const struct {
  const gchar *label;
  const gchar *pixmap;
} pix[] = {
  { "cd",         GTK_STOCK_CDROM                       },
  { "line",       GNOME_STOCK_LINE_IN                   },
  { "mic",        GNOME_STOCK_MIC                       },
  { "mix",        GNOME_VOLUME_CONTROL_STOCK_MIXER      },
  { "pcm",        GNOME_VOLUME_CONTROL_STOCK_TONE       },
  { "headphone",  GNOME_VOLUME_CONTROL_STOCK_HEADPHONES },
  { "phone",      GNOME_VOLUME_CONTROL_STOCK_PHONE      },
  { "speaker",    GNOME_STOCK_VOLUME                    },
  { "video",      GNOME_VOLUME_CONTROL_STOCK_VIDEO      },
  { "volume",     GNOME_VOLUME_CONTROL_STOCK_TONE       },
  { "master",     GNOME_VOLUME_CONTROL_STOCK_TONE       },
  { "3d",         GNOME_VOLUME_CONTROL_STOCK_3DSOUND    },
  { NULL, NULL }
};

/*
 * UI responses.
 */

static void
cb_mute_toggled (GnomeVolumeControlButton *button,
		 gpointer                  data)
{
  GnomeVolumeControlTrack *ctrl = data;

  if (ctrl->locked)
    return;

  pulse_mixer_set_mute (ctrl->mixer, ctrl->track,
			!gnome_volume_control_button_get_active (button));
}

static void
cb_record_toggled (GnomeVolumeControlButton *button,
		   gpointer                  data)
{
  GnomeVolumeControlTrack *ctrl = data;

  if (ctrl->locked)
    return;

  pulse_mixer_set_record (ctrl->mixer, ctrl->track,
			  gnome_volume_control_button_get_active (button));
}

static void
cb_toggle_changed (GtkToggleButton *button,
		   gpointer         data)
{
  GnomeVolumeControlTrack *ctrl = data;

  if (ctrl->locked)
    return;

  pulse_mixer_set_mute (ctrl->mixer, ctrl->track,
			!gtk_toggle_button_get_active (button));
}

static void
cb_option_changed (GtkComboBox *box,
		   gpointer     data)
{
  GnomeVolumeControlTrack *ctrl = data;
  GtkTreeIter iter;
  GtkTreeModel *model;
  gchar *opt = NULL;

  if (ctrl->locked)
    return;

  if (gtk_combo_box_get_active_iter (box, &iter)) {
    model = gtk_combo_box_get_model (box);
    gtk_tree_model_get (model, &iter, 0, &opt, -1);
    if (opt) {
      pulse_mixer_set_option (ctrl->mixer, PULSE_MIXER_OPTIONS (ctrl->track), opt);
      g_free (opt);
    }
  }
}

/*
 * Live update callback from PulseMixer.
 */

static void
cb_mixer_changed (PulseMixer *mixer,
		  gpointer    data)
{
  GnomeVolumeControlTrack *trkw = data;
  gboolean mute = PULSE_MIXER_TRACK_HAS_FLAG (trkw->track,
					      PULSE_MIXER_TRACK_MUTE);
  gboolean record = PULSE_MIXER_TRACK_HAS_FLAG (trkw->track,
						PULSE_MIXER_TRACK_RECORD);

  if (trkw->locked)
    return;
  trkw->locked = TRUE;

  if (trkw->mute) {
    if (gnome_volume_control_button_get_active (trkw->mute) == mute) {
      gnome_volume_control_button_set_active (trkw->mute, !mute);
    }
  }

  if (trkw->record) {
    if (gnome_volume_control_button_get_active (trkw->record) != record) {
      gnome_volume_control_button_set_active (trkw->record, record);
    }
  }

  if (trkw->toggle) {
    if (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (trkw->toggle)) == mute) {
      gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (trkw->toggle), !mute);
    }
  }

  trkw->locked = FALSE;
}

/*
 * Actual UI code.
 */

static GnomeVolumeControlTrack *
gnome_volume_control_track_add_title (GtkTable        *table,
				      gint             tab_pos,
				      GtkOrientation   orientation,
				      PulseMixer      *mixer,
				      PulseMixerTrack *track,
				      GtkWidget       *l_sep,
				      GtkWidget       *r_sep)
{
  GnomeVolumeControlTrack *ctrl;
  const gchar *icon_stock = NULL;
  const gchar *track_label = track->label ? track->label : "";
  gboolean found = FALSE;
  gint i;

  /* start */
  ctrl = g_new0 (GnomeVolumeControlTrack, 1);
  ctrl->mixer = g_object_ref (mixer);
  ctrl->track = g_object_ref (track);
  ctrl->left_separator = l_sep;
  ctrl->right_separator = r_sep;
  ctrl->visible = TRUE;
  ctrl->table = table;
  ctrl->pos = tab_pos;
  ctrl->changed_id = g_signal_connect (mixer, "changed",
				       G_CALLBACK (cb_mixer_changed), ctrl);

  /* image (optional) */
  for (i = 0; !found && pix[i].label != NULL; i++) {
    gchar *label_l = g_strdup (track_label);
    gint pos;

    for (pos = 0; label_l[pos] != '\0'; pos++)
      label_l[pos] = g_ascii_tolower (label_l[pos]);

    if (g_strrstr (label_l, pix[i].label) != NULL) {
      icon_stock = pix[i].pixmap;
      found = TRUE;
    }

    g_free (label_l);
  }

  if (icon_stock == NULL) {
    if (PULSE_MIXER_TRACK_HAS_FLAG (track, PULSE_MIXER_TRACK_INPUT))
      icon_stock = GNOME_STOCK_MIC;
    else if (PULSE_MIXER_TRACK_HAS_FLAG (track, PULSE_MIXER_TRACK_OUTPUT))
      icon_stock = GNOME_STOCK_VOLUME;
  }

  if (icon_stock != NULL) {
    if ((ctrl->image = gtk_image_new_from_stock (icon_stock, GTK_ICON_SIZE_MENU)) != NULL) {
      gtk_misc_set_alignment (GTK_MISC (ctrl->image), 0.5, 0.5);
      if (orientation == GTK_ORIENTATION_VERTICAL) {
        gtk_table_attach (GTK_TABLE (table), ctrl->image,
			  tab_pos, tab_pos + 1, 0, 1,
			  GTK_EXPAND, 0, 0, 0);
      } else {
        gtk_table_attach (GTK_TABLE (table), ctrl->image,
			  0, 1, tab_pos, tab_pos + 1,
			  0, GTK_EXPAND, 0, 0);
      }
      gtk_widget_show (ctrl->image);
    }
  }

  /* text label */
  if (orientation == GTK_ORIENTATION_HORIZONTAL) {
    gchar *str = g_strdup_printf (_("%s:"), track_label);
    ctrl->label = gtk_label_new (str);
    g_free (str);
    gtk_misc_set_alignment (GTK_MISC (ctrl->label), 0.0, 0.5);
  } else {
    ctrl->label = gtk_label_new (track_label);
  }
  if (orientation == GTK_ORIENTATION_VERTICAL) {
    gtk_table_attach (table, ctrl->label,
		      tab_pos, tab_pos + 1, 1, 2,
		      GTK_EXPAND, 0, 0, 0);
  } else {
    gtk_table_attach (table, ctrl->label,
		      1, 2, tab_pos, tab_pos + 1,
		      GTK_FILL, GTK_EXPAND, 0, 0);
  }
  gtk_widget_show (ctrl->label);

  return ctrl;
}

static void
gnome_volume_control_track_put_switch (GtkTable *table,
				       gint      tab_pos,
				       GnomeVolumeControlTrack *ctrl,
				       GnomeAppBar *appbar)
{
  GtkWidget *button;
  AtkObject *accessible;
  gchar *accessible_name, *msg;

  /* container box */
  ctrl->buttonbox = gtk_hbox_new (FALSE, 0);
  gtk_table_attach (GTK_TABLE (table), ctrl->buttonbox,
		    tab_pos, tab_pos + 1,
		    4, 5, GTK_EXPAND, 0, 0, 0);
  gtk_widget_show (ctrl->buttonbox);

  /* mute button */
  msg = g_strdup_printf (_("Mute/unmute %s"), ctrl->track->label);
  button = gnome_volume_control_button_new (GNOME_VOLUME_CONTROL_STOCK_PLAY,
					    GNOME_VOLUME_CONTROL_STOCK_NOPLAY,
					    appbar, msg);
  ctrl->mute = GNOME_VOLUME_CONTROL_BUTTON (button);
  g_free (msg);
  ctrl->locked = TRUE;
  gnome_volume_control_button_set_active (GNOME_VOLUME_CONTROL_BUTTON (button),
					  !PULSE_MIXER_TRACK_HAS_FLAG (ctrl->track,
					       PULSE_MIXER_TRACK_MUTE));
  ctrl->locked = FALSE;
  g_signal_connect (G_OBJECT (button), "clicked",
		    G_CALLBACK (cb_mute_toggled), ctrl);

  /* a11y */
  accessible = gtk_widget_get_accessible (button);
  if (GTK_IS_ACCESSIBLE (accessible)) {
    accessible_name = g_strdup_printf (_("Track %s: mute"),
				       ctrl->track->label);
    atk_object_set_name (accessible, accessible_name);
    g_free (accessible_name);
  }

  /* show */
  gtk_box_pack_start (GTK_BOX (ctrl->buttonbox), button,
		      FALSE, FALSE, 0);
  gtk_widget_show (button);
}

GnomeVolumeControlTrack *
gnome_volume_control_track_add_playback (GtkTable        *table,
					 gint             tab_pos,
					 PulseMixer      *mixer,
					 PulseMixerTrack *track,
					 GtkWidget       *l_sep,
					 GtkWidget       *r_sep,
					 GnomeAppBar     *appbar)
{
  GnomeVolumeControlTrack *ctrl;

  /* image, title */
  ctrl = gnome_volume_control_track_add_title (table, tab_pos,
					       GTK_ORIENTATION_VERTICAL,
					       mixer, track, l_sep, r_sep);

  /* switch exception (no sliders) */
  if (track->num_channels == 0) {
    gnome_volume_control_track_put_switch (table, tab_pos, ctrl, appbar);
    return ctrl;
  }

  ctrl->sliderbox = gnome_volume_control_volume_new (ctrl->mixer,
						     ctrl->track, 6,
						     appbar);
  gtk_table_attach (GTK_TABLE (table), ctrl->sliderbox,
		    tab_pos, tab_pos + 1, 2, 3,
		    GTK_EXPAND, GTK_EXPAND | GTK_FILL, 0, 0);
  gtk_widget_show (ctrl->sliderbox);

  /* mute button */
  gnome_volume_control_track_put_switch (table, tab_pos, ctrl, appbar);

  return ctrl;
}

GnomeVolumeControlTrack *
gnome_volume_control_track_add_capture (GtkTable        *table,
					gint             tab_pos,
					PulseMixer      *mixer,
					PulseMixerTrack *track,
					GtkWidget       *l_sep,
					GtkWidget       *r_sep,
					GnomeAppBar     *appbar)
{
  GnomeVolumeControlTrack *ctrl;
  GtkWidget *button;
  AtkObject *accessible;
  gchar *accessible_name, *msg;

  ctrl = gnome_volume_control_track_add_playback (table, tab_pos, mixer,
						  track, l_sep, r_sep,
						  appbar);
  if (track->num_channels == 0) {
    return ctrl;
  }

  /* record button */
  msg = g_strdup_printf (_("Toggle audio capture from %s"), ctrl->track->label);
  button = gnome_volume_control_button_new (GNOME_VOLUME_CONTROL_STOCK_RECORD,
					    GNOME_VOLUME_CONTROL_STOCK_NORECORD,
					    appbar, msg);
  ctrl->record = GNOME_VOLUME_CONTROL_BUTTON (button);
  g_free (msg);
  ctrl->locked = TRUE;
  gnome_volume_control_button_set_active (GNOME_VOLUME_CONTROL_BUTTON (button),
					  PULSE_MIXER_TRACK_HAS_FLAG (track,
					      PULSE_MIXER_TRACK_RECORD));
  ctrl->locked = FALSE;
  g_signal_connect (G_OBJECT (button), "clicked",
		    G_CALLBACK (cb_record_toggled), ctrl);

  /* a11y */
  accessible = gtk_widget_get_accessible (button);
  if (GTK_IS_ACCESSIBLE (accessible)) {
    accessible_name = g_strdup_printf (_("Track %s: audio capture"),
				       track->label);
    atk_object_set_name (accessible, accessible_name);
    g_free (accessible_name);
  }

  /* attach, show */
  gtk_box_pack_start (GTK_BOX (ctrl->buttonbox), button,
		      FALSE, FALSE, 0);
  gtk_widget_show (button);

  return ctrl;
}

GnomeVolumeControlTrack *
gnome_volume_control_track_add_switch (GtkTable        *table,
				       gint             tab_pos,
				       PulseMixer      *mixer,
				       PulseMixerTrack *track,
				       GtkWidget       *l_sep,
				       GtkWidget       *r_sep,
				       GnomeAppBar     *appbar)
{
  GnomeVolumeControlTrack *ctrl;

  /* image, title */
  ctrl = gnome_volume_control_track_add_title (table, tab_pos,
					       GTK_ORIENTATION_HORIZONTAL,
					       mixer, track, l_sep, r_sep);
  ctrl->toggle = gtk_check_button_new ();
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (ctrl->toggle),
				!PULSE_MIXER_TRACK_HAS_FLAG (ctrl->track,
					PULSE_MIXER_TRACK_MUTE));

  /* attach'n'show */
  gtk_table_attach (GTK_TABLE (table), ctrl->toggle,
		    2, 3, tab_pos, tab_pos + 1,
		    GTK_EXPAND | GTK_FILL, GTK_EXPAND, 0, 0);
  g_signal_connect (ctrl->toggle, "toggled",
		    G_CALLBACK (cb_toggle_changed), ctrl);
  gtk_widget_show (ctrl->toggle);

  return ctrl;
}

GnomeVolumeControlTrack *
gnome_volume_control_track_add_option (GtkTable        *table,
				       gint             tab_pos,
				       PulseMixer      *mixer,
				       PulseMixerTrack *track,
				       GtkWidget       *l_sep,
				       GtkWidget       *r_sep,
				       GnomeAppBar     *appbar)
{
  GnomeVolumeControlTrack *ctrl;
  PulseMixerOptions *options = PULSE_MIXER_OPTIONS (track);
  const GList *opt;
  AtkObject *accessible;
  gchar *accessible_name;
  gint i = 0;
  const gchar *active_opt;

  ctrl = gnome_volume_control_track_add_title (table, tab_pos,
					       GTK_ORIENTATION_HORIZONTAL,
					       mixer, track, l_sep, r_sep);

  /* optionmenu */
  active_opt = pulse_mixer_get_option (mixer, options);
  ctrl->options = gtk_combo_box_new_text ();
  for (opt = options->values; opt != NULL; opt = opt->next, i++) {
    gtk_combo_box_append_text (GTK_COMBO_BOX (ctrl->options), opt->data);
    if (active_opt != NULL && strcmp (active_opt, opt->data) == 0) {
      gtk_combo_box_set_active (GTK_COMBO_BOX (ctrl->options), i);
    }
  }

  /* a11y */
  accessible = gtk_widget_get_accessible (ctrl->options);
  if (GTK_IS_ACCESSIBLE (accessible)) {
    accessible_name = g_strdup_printf (_("%s Option Selection"),
				       ctrl->track->label);
    atk_object_set_name (accessible, accessible_name);
    g_free (accessible_name);
  }
  gtk_widget_show (ctrl->options);
  g_signal_connect (ctrl->options, "changed",
		    G_CALLBACK (cb_option_changed), ctrl);

  /* attach'n'show */
  gtk_table_attach (GTK_TABLE (table), ctrl->options,
		    2, 3, tab_pos, tab_pos + 1,
		    GTK_EXPAND | GTK_FILL, GTK_EXPAND, 0, 0);
  gtk_widget_show (ctrl->options);

  return ctrl;
}

void
gnome_volume_control_track_free (GnomeVolumeControlTrack *track)
{
  if (!track)
    return;

  if (track->mixer && track->changed_id != 0) {
    g_signal_handler_disconnect (track->mixer, track->changed_id);
    track->changed_id = 0;
  }

  g_clear_object (&track->track);
  g_clear_object (&track->mixer);

  g_free (track);
}

void
gnome_volume_control_track_show (GnomeVolumeControlTrack *track,
				 gboolean visible)
{
  if (track->visible == visible)
    return;

#define func(w) \
  if (w != NULL) { \
    if (visible) { \
      gtk_widget_show (w); \
    } else { \
      gtk_widget_hide (w); \
    } \
  }

  func (track->label);
  func (track->image);
  func (track->sliderbox);
  func (track->buttonbox);
  func (track->toggle);
  func (track->options);

#undef func

  track->visible = visible;

  /* get rid of spacing between hidden tracks */
  if (visible) {
    if (track->options) {
      gtk_table_set_row_spacing (track->table,
				 track->pos, 6);
      if (track->pos > 0)
        gtk_table_set_row_spacing (track->table,
				   track->pos - 1, 6);
    } else if (!track->toggle) {
      gtk_table_set_col_spacing (track->table,
				 track->pos, 6);
      if (track->pos > 0)
        gtk_table_set_col_spacing (track->table,
				   track->pos - 1, 6);
    }
  } else {
    if (track->options) {
      gtk_table_set_row_spacing (track->table,
				 track->pos, 0);
      if (track->pos > 0)
        gtk_table_set_row_spacing (track->table,
				   track->pos - 1, 0);
    } else if (!track->toggle) {
      gtk_table_set_col_spacing (track->table,
				 track->pos, 0);
      if (track->pos > 0)
        gtk_table_set_col_spacing (track->table,
				   track->pos - 1, 0);
    }
  }
}
