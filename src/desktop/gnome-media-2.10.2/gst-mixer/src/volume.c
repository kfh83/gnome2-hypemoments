/* GNOME Volume Control
 * Copyright (C) 2003-2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * volume.c: representation of a track's volume channels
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

#include <math.h>
#include <gnome.h>
#include <gdk/gdkx.h>
#include <gtk/gtk.h>

#include "button.h"
#include "stock.h"
#include "volume.h"

static void	gnome_volume_control_volume_dispose	(GObject   *object);

static void	gnome_volume_control_volume_size_req	(GtkWidget *widget,
							 GtkRequisition *req);
static void	gnome_volume_control_volume_size_alloc	(GtkWidget *widget,
							 GtkAllocation *alloc);
static gboolean	gnome_volume_control_volume_expose	(GtkWidget *widget,
							 GdkEventExpose *expose);

static void	cb_volume_changed			(GtkAdjustment *adj,
							 gpointer   data);
static void	cb_lock_toggled				(GnomeVolumeControlButton *button,
							 gpointer   data);
static void	cb_mixer_changed			(PulseMixer *mixer,
							 gpointer    data);

G_DEFINE_TYPE (GnomeVolumeControlVolume, gnome_volume_control_volume, GTK_TYPE_FIXED)

static void
gnome_volume_control_volume_class_init (GnomeVolumeControlVolumeClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *gtkwidget_class = GTK_WIDGET_CLASS (klass);

  gobject_class->dispose = gnome_volume_control_volume_dispose;
  gtkwidget_class->size_allocate = gnome_volume_control_volume_size_alloc;
  gtkwidget_class->size_request = gnome_volume_control_volume_size_req;
  gtkwidget_class->expose_event = gnome_volume_control_volume_expose;
}

static void
gnome_volume_control_volume_init (GnomeVolumeControlVolume *vol)
{
  gtk_fixed_set_has_window (GTK_FIXED (vol), TRUE);

  vol->mixer = NULL;
  vol->track = NULL;
  vol->padding = 6;
  vol->scales = NULL;
  vol->button = NULL;
  vol->locked = FALSE;
  vol->appbar = NULL;
  vol->changed_id = 0;
}

static gboolean
cb_mouseover (GtkScale *scale,
	      GdkEventCrossing *event,
	      gpointer data)
{
  GnomeVolumeControlVolume *vol = data;
  gchar *msg;
  const gchar *chan;
  GList *items;
  gint n = 0;

  if (!vol->appbar || !vol->track)
    return FALSE;

  for (items = vol->scales; items != NULL; items = items->next, n++)
    if (items->data == scale)
      break;
  g_return_val_if_fail (items != NULL, FALSE);

  if (vol->track->num_channels == 1) {
    chan = _("mono");
  } else if (vol->track->num_channels == 2) {
    chan = (n == 0) ? _("left") : _("right");
  } else {
    switch (n) {
      case 0:  chan = _("front left"); break;
      case 1:  chan = _("front right"); break;
      case 2:  chan = _("rear left"); break;
      case 3:  chan = _("rear right"); break;
      case 4:  chan = _("front center"); break;
      /* Translators: This is the name of a surround sound channel. It
       * stands for "Low-Frequency Effects". If you're not sure that
       * this has an established and different translation in your
       * language, leave it unchanged. */
      case 5:  chan = _("LFE"); break;
      case 6:  chan = _("side left"); break;
      case 7:  chan = _("side right"); break;
      default: chan = _("unknown"); break;
    }
  }

  msg = g_strdup_printf (_("Volume of %s channel on %s"),
      chan, vol->track->label);
  gnome_appbar_push (vol->appbar, msg);
  g_free (msg);

  return FALSE;
}

static gboolean
cb_mouseout (GtkScale *scale,
	     GdkEventCrossing *event,
	     gpointer data)
{
  GnomeVolumeControlVolume *vol = data;

  if (vol->appbar)
    gnome_appbar_pop (vol->appbar);

  return FALSE;
}

static GtkWidget *
get_scale (GnomeVolumeControlVolume *vol,
	   gint num_chan,
	   gint volume)
{
  GtkWidget *slider;
  GtkObject *adj;
  AtkObject *accessible;
  gchar *accessible_name;

  adj = gtk_adjustment_new (volume,
			    vol->track->min_volume,
			    vol->track->max_volume,
			    1.0, 1.0, 0.0);
  g_signal_connect (adj, "value_changed",
		    G_CALLBACK (cb_volume_changed), vol);
  slider = gtk_vscale_new (GTK_ADJUSTMENT (adj));
  gtk_scale_set_draw_value (GTK_SCALE (slider), FALSE);
  gtk_range_set_inverted (GTK_RANGE (slider), TRUE);
  g_signal_connect (slider, "enter-notify-event",
		    G_CALLBACK (cb_mouseover), vol);
  g_signal_connect (slider, "leave-notify-event",
		    G_CALLBACK (cb_mouseout), vol);

  /* a11y */
  accessible = gtk_widget_get_accessible (slider);
  if (GTK_IS_ACCESSIBLE (accessible)) {
    if (vol->track->num_channels == 1) {
      accessible_name = g_strdup_printf (_("Track %s"),
					 vol->track->label);
    } else {
      gchar *accessible_desc = g_strdup_printf (_("Channel %d of track %s"),
						num_chan + 1,
						vol->track->label);
      accessible_name = g_strdup_printf (_("Track %s, channel %d"),
					 vol->track->label, num_chan + 1);
      atk_object_set_description (accessible, accessible_desc);
      g_free (accessible_desc);
    }
    atk_object_set_name (accessible, accessible_name);
    g_free (accessible_name);
  }

  return slider;
}

static void
get_button (GnomeVolumeControlVolume *vol,
	    const gint *volumes)
{
  AtkObject *accessible;
  gchar *accessible_name, *msg;
  gint n;

  msg = g_strdup_printf (_("Lock channels for %s together"), vol->track->label);
  vol->button = gnome_volume_control_button_new ("chain.png",
						 "chain-broken.png",
						 vol->appbar, msg);
  g_object_ref_sink (vol->button);
  g_free (msg);
  g_signal_connect (vol->button, "clicked",
		    G_CALLBACK (cb_lock_toggled), vol);
  for (n = 1; n < vol->track->num_channels; n++) {
    /* default, unlocked */
    if (volumes[n] != volumes[0])
      break;
  }
  vol->locked = TRUE;
  gnome_volume_control_button_set_active (GNOME_VOLUME_CONTROL_BUTTON (vol->button),
					  n == vol->track->num_channels);
  vol->locked = FALSE;

  /* a11y */
  accessible = gtk_widget_get_accessible (vol->button);
  if (GTK_IS_ACCESSIBLE (accessible)) {
    accessible_name = g_strdup_printf (_("Track %s: lock channels together"),
				       vol->track->label);
    atk_object_set_name (accessible, accessible_name);
    g_free (accessible_name);
  }
}

GtkWidget *
gnome_volume_control_volume_new (PulseMixer      *mixer,
				 PulseMixerTrack *track,
				 gint             padding,
				 GnomeAppBar     *appbar)
{
  GnomeVolumeControlVolume *vol;
  gint *volumes, n;

  g_return_val_if_fail (PULSE_IS_MIXER (mixer), NULL);
  g_return_val_if_fail (PULSE_IS_MIXER_TRACK (track), NULL);
  g_return_val_if_fail (track->num_channels > 0, NULL);

  /* volume */
  vol = g_object_new (GNOME_VOLUME_CONTROL_TYPE_VOLUME, NULL);
  vol->mixer = g_object_ref (mixer);
  vol->track = g_object_ref (track);
  vol->appbar = appbar;
  if (padding >= 0)
    vol->padding = padding;

  /* sliders */
  volumes = g_new0 (gint, track->num_channels);
  pulse_mixer_get_volume (mixer, track, volumes);
  for (n = 0; n < track->num_channels; n++) {
    GtkWidget *slider;

    /* we will reposition the widget once we're drawing up */
    slider = get_scale (vol, n, volumes[n]);
    gtk_fixed_put (GTK_FIXED (vol), slider, 0, 0);
    gtk_widget_show (slider);
    vol->scales = g_list_append (vol->scales, slider);
  }

  /* chainbutton */
  get_button (vol, volumes);
  if (track->num_channels > 1) {
    gtk_fixed_put (GTK_FIXED (vol), vol->button, 0, 0);
    gtk_widget_show (vol->button);
  }

  g_free (volumes);

  /* live updates from PulseAudio */
  vol->changed_id = g_signal_connect (mixer, "changed",
				      G_CALLBACK (cb_mixer_changed), vol);

  return GTK_WIDGET (vol);
}

static void
gnome_volume_control_volume_dispose (GObject *object)
{
  GnomeVolumeControlVolume *vol = GNOME_VOLUME_CONTROL_VOLUME (object);

  if (vol->mixer && vol->changed_id != 0) {
    g_signal_handler_disconnect (vol->mixer, vol->changed_id);
    vol->changed_id = 0;
  }

  g_clear_object (&vol->button);
  g_clear_object (&vol->track);
  g_clear_object (&vol->mixer);

  if (vol->scales) {
    g_list_free (vol->scales);
    vol->scales = NULL;
  }

  G_OBJECT_CLASS (gnome_volume_control_volume_parent_class)->dispose (object);
}

/*
 * Gtk/GDK virtual functions for size negotiation.
 */

static void
gnome_volume_control_volume_size_req (GtkWidget *widget,
				      GtkRequisition *req)
{
  GnomeVolumeControlVolume *vol = GNOME_VOLUME_CONTROL_VOLUME (widget);
  GtkRequisition but_req, scale_req;

  if (!vol->button || !vol->scales || !vol->track) {
    req->width = 0;
    req->height = 0;
    return;
  }

  /* request size of kids */
  GTK_WIDGET_GET_CLASS (vol->button)->size_request (vol->button, &but_req);
  GTK_WIDGET_GET_CLASS (vol->scales->data)->size_request (vol->scales->data,
							  &scale_req);
  if (scale_req.height < 100)
    scale_req.height = 100;

  /* calculate our own size from that */
  req->width = scale_req.width * vol->track->num_channels +
      vol->padding * (vol->track->num_channels - 1);
  req->height = scale_req.height + but_req.height;
}

static void
gnome_volume_control_volume_size_alloc (GtkWidget *widget,
					GtkAllocation *alloc)
{
  GnomeVolumeControlVolume *vol = GNOME_VOLUME_CONTROL_VOLUME (widget);
  GtkRequisition but_req, scale_req;
  GtkAllocation but_all, scale_all;
  gint x_offset, but_deco_width, n = 0;
  GList *scales;

  if (!vol->button || !vol->scales || !vol->track) {
    GTK_WIDGET_CLASS (gnome_volume_control_volume_parent_class)->size_allocate (widget, alloc);
    return;
  }

  /* loop? */
  if (alloc->x == widget->allocation.x &&
      alloc->y == widget->allocation.y &&
      alloc->width == widget->allocation.width &&
      alloc->height == widget->allocation.height)
    return;

  /* request size of kids */
  GTK_WIDGET_GET_CLASS (vol->button)->size_request (vol->button, &but_req);
  GTK_WIDGET_GET_CLASS (vol->scales->data)->size_request (vol->scales->data,
							  &scale_req);

  /* calculate */
  x_offset = (alloc->width - ((vol->track->num_channels * scale_req.width) +
      (vol->track->num_channels - 1) * vol->padding)) / 2;
  scale_all.width = scale_req.width;
  scale_all.height = alloc->height - but_req.height;
  scale_all.y = 0;
  but_deco_width = alloc->width - (2 * x_offset);
  but_all.width = but_req.width;
  but_all.height = but_req.height;
  but_all.x = x_offset + (but_deco_width - but_req.width) / 2;
  but_all.y = alloc->height - but_req.height;

  /* tell sliders */
  for (scales = vol->scales; scales != NULL; scales = scales->next, n++) {
    scale_all.x = x_offset + n * (scale_req.width + vol->padding);
    gtk_fixed_move (GTK_FIXED (vol), scales->data, scale_all.x, scale_all.y);
    gtk_widget_set_size_request (scales->data, scale_all.width, scale_all.height);
  }

  /* tell button */
  if (vol->track->num_channels > 1) {
    gtk_fixed_move (GTK_FIXED (vol), vol->button, but_all.x, but_all.y);
    gtk_widget_set_size_request (vol->button, but_all.width, but_all.height);
  }

  /* parent will resize window */
  GTK_WIDGET_CLASS (gnome_volume_control_volume_parent_class)->size_allocate (widget, alloc);
}

static gboolean
gnome_volume_control_volume_expose (GtkWidget *widget,
				    GdkEventExpose *expose)
{
  GnomeVolumeControlVolume *vol = GNOME_VOLUME_CONTROL_VOLUME (widget);

  /* clear background */
  gdk_window_clear_area (widget->window, 0, 0,
			 widget->allocation.width,
			 widget->allocation.height);

  if (vol->track && vol->track->num_channels > 1 && vol->button && vol->scales) {
    gint x_offset, y_offset, height, width;
    GtkRequisition scale_req, but_req;
    GdkPoint points[3];

    /* request size of kids */
    GTK_WIDGET_GET_CLASS (vol->button)->size_request (vol->button, &but_req);
    GTK_WIDGET_GET_CLASS (vol->scales->data)->size_request (vol->scales->data,
							    &scale_req);

    /* calculate */
    x_offset = (widget->allocation.width -
        ((vol->track->num_channels * scale_req.width) +
        (vol->track->num_channels - 1) * vol->padding)) / 2;
    y_offset = widget->allocation.height - but_req.height;
    width = widget->allocation.width - (2 * x_offset + but_req.width);
    height = but_req.height / 2;
    points[0].y = y_offset + 3;
    points[1].y = points[2].y = points[0].y + height - 3;

    /* draw chainbutton decorations */
    points[0].x = points[1].x = x_offset + 3;
    points[2].x = points[0].x + width - 6;
    gtk_paint_polygon (widget->style, widget->window,
		       GTK_WIDGET_STATE (widget),
		       GTK_SHADOW_ETCHED_IN,
		       &expose->area, widget, "hseparator",
		       points, 3, FALSE);

    points[0].x = points[1].x = widget->allocation.width - x_offset - 3;
    points[2].x = points[0].x - width + 6;
    gtk_paint_polygon (widget->style, widget->window,
		       GTK_WIDGET_STATE (widget),
		       GTK_SHADOW_ETCHED_IN,
		       &expose->area, widget, "hseparator",
		       points, 3, FALSE);
  }

  /* take care of redrawing the kids */
  return GTK_WIDGET_CLASS (gnome_volume_control_volume_parent_class)->expose_event (widget, expose);
}

/*
 * Signal handlers.
 */

static void
cb_volume_changed (GtkAdjustment *_adj,
		   gpointer       data)
{
  GnomeVolumeControlVolume *vol = data;
  gint *volumes, i = 0;
  GList *scales;

  if (vol->locked || !vol->mixer || !vol->track)
    return;
  vol->locked = TRUE;
  volumes = g_new (gint, vol->track->num_channels);

  for (scales = vol->scales; scales != NULL; scales = scales->next) {
    GtkAdjustment *adj = gtk_range_get_adjustment (scales->data);

    if (gnome_volume_control_button_get_active (
            GNOME_VOLUME_CONTROL_BUTTON (vol->button))) {
      gtk_adjustment_set_value (adj, gtk_adjustment_get_value (_adj));
      volumes[i++] = (gint) lrint (gtk_adjustment_get_value (_adj));
    } else {
      volumes[i++] = (gint) lrint (gtk_adjustment_get_value (adj));
    }
  }

  pulse_mixer_set_volume (vol->mixer, vol->track, volumes);

  g_free (volumes);
  vol->locked = FALSE;
}

/*
 * To be called after unmuting.
 */

void
gnome_volume_control_volume_sync (GnomeVolumeControlVolume *vol)
{
  if (vol && vol->scales != NULL)
    cb_volume_changed (gtk_range_get_adjustment (vol->scales->data), vol);
}

static void
cb_lock_toggled (GnomeVolumeControlButton *button,
		 gpointer                  data)
{
  GnomeVolumeControlVolume *vol = data;

  if (vol->locked)
    return;

  if (gnome_volume_control_button_get_active (
          GNOME_VOLUME_CONTROL_BUTTON (vol->button))) {
    /* get the mean value, and set it on the first adjustment.
     * the cb_volume_changed () callback will take care of the
     * rest. */
    gdouble volume = 0.0;
    gint num = 0;
    GList *scales;

    for (scales = vol->scales; scales != NULL; scales = scales->next) {
      GtkAdjustment *adj = gtk_range_get_adjustment (scales->data);

      num++;
      volume += gtk_adjustment_get_value (adj);
    }

    /* safety check */
    if (vol->scales != NULL && num > 0) {
      gtk_adjustment_set_value (gtk_range_get_adjustment (vol->scales->data),
				volume / num);
    }
  }
}

/*
 * See if our volume is zero.
 */

void
gnome_volume_control_volume_ask (GnomeVolumeControlVolume *vol,
				 gboolean *real_zero,
				 gboolean *slider_zero)
{
  GList *scales;
  gint *volumes, n, tot = 0;

  g_return_if_fail (vol != NULL && vol->mixer != NULL && vol->track != NULL);

  volumes = g_new (gint, vol->track->num_channels);
  pulse_mixer_get_volume (vol->mixer, vol->track, volumes);
  for (n = 0; n < vol->track->num_channels; n++)
    tot += volumes[n];
  g_free (volumes);
  *real_zero = (tot == 0);

  *slider_zero = TRUE;
  for (scales = vol->scales; scales != NULL; scales = scales->next) {
    GtkAdjustment *adj = gtk_range_get_adjustment (scales->data);

    if ((gint) lrint (gtk_adjustment_get_value (adj)) != 0) {
      *slider_zero = FALSE;
      break;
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
  GnomeVolumeControlVolume *vol = GNOME_VOLUME_CONTROL_VOLUME (data);
  gint *volumes, n;
  GList *scales;

  if (vol->locked || !vol->mixer || !vol->track || !vol->scales)
    return;
  vol->locked = TRUE;

  volumes = g_new (gint, vol->track->num_channels);
  pulse_mixer_get_volume (vol->mixer, vol->track, volumes);

  for (n = 0, scales = vol->scales;
       scales != NULL && n < vol->track->num_channels;
       scales = scales->next, n++) {
    GtkAdjustment *adj = gtk_range_get_adjustment (scales->data);

    if ((gint) lrint (gtk_adjustment_get_value (adj)) != volumes[n]) {
      gtk_range_set_value (scales->data, volumes[n]);
    }

    /* release lock if channels diverged externally */
    if (volumes[n] != volumes[0] && vol->button) {
      gnome_volume_control_button_set_active (
          GNOME_VOLUME_CONTROL_BUTTON (vol->button), FALSE);
    }
  }

  g_free (volumes);
  vol->locked = FALSE;
}
