/*
 * vu-meter -- A volume units meter using PulseAudio
 * Copyright (C) 1998 Gregory McLean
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
 * Software Foundation, Inc., 59 Temple Place - Suite 330, Cambridge, MA
 * 02139, USA.
 *
 * Eye candy!
 */
#include <config.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <gnome.h>
#include <pulse/pulseaudio.h>
#include <pulse/glib-mainloop.h>
#include "gtkledbar.h"

#define RATE 44100

typedef struct _vumeter {
	double            l_level;
	double            r_level;
	gboolean          record;
	gboolean          active;
	pa_glib_mainloop *pa_ml;
	pa_context       *pa_ctx;
	pa_stream        *pa_stream;
} vumeter;

static GtkWidget *dial[2];
static GtkWidget *window;
static char *server_host = NULL;

static gboolean
save_state (GnomeClient *client,
	    int phase,
	    GnomeRestartStyle save_style,
	    int shutdown,
	    GnomeInteractStyle inter_style,
	    int fast,
	    gpointer client_data)
{
	char *argv[] = { NULL };

	argv[0] = (char *) client_data;
	gnome_client_set_clone_command (client, 1, argv);
	gnome_client_set_restart_command (client, 1, argv);

	return TRUE;
}

static void
stream_read_cb (pa_stream *s, size_t nbytes, void *userdata)
{
	vumeter *meter = (vumeter *) userdata;
	const void *data = NULL;
	size_t length = 0;

	while (pa_stream_peek (s, &data, &length) >= 0) {
		if (length == 0)
			break;

		if (data != NULL) {
			const int16_t *samples = (const int16_t *) data;
			size_t n_frames = length / (sizeof (int16_t) * 2);
			int32_t max_l = 0;
			int32_t max_r = 0;
			size_t i;

			for (i = 0; i < n_frames; i++) {
				int32_t vl = abs ((int) samples[2 * i]);
				int32_t vr = abs ((int) samples[2 * i + 1]);
				if (vl > max_l)
					max_l = vl;
				if (vr > max_r)
					max_r = vr;
			}

			meter->l_level = (double) max_l / 32768.0;
			meter->r_level = (double) max_r / 32768.0;
			if (meter->l_level > 1.0)
				meter->l_level = 1.0;
			if (meter->r_level > 1.0)
				meter->r_level = 1.0;

			led_bar_light_percent (dial[0], (gfloat) meter->l_level);
			led_bar_light_percent (dial[1], (gfloat) meter->r_level);
			meter->active = TRUE;
		}

		pa_stream_drop (s);
	}
}

static void
context_state_cb (pa_context *c, void *userdata)
{
	vumeter *meter = (vumeter *) userdata;
	pa_context_state_t state = pa_context_get_state (c);

	switch (state) {
	case PA_CONTEXT_READY: {
		pa_sample_spec ss;
		pa_buffer_attr attr;
		const char *device;
		const char *stream_name;

		ss.format = PA_SAMPLE_S16LE;
		ss.rate = RATE;
		ss.channels = 2;

		memset (&attr, 0, sizeof (attr));
		attr.maxlength = (uint32_t) -1;
		attr.fragsize = (uint32_t) (RATE / 25 * 2 * sizeof (int16_t));

		stream_name = meter->record ? "recording_level_meter" : "volume_meter";
		device = meter->record ? "@DEFAULT_SOURCE@" : "@DEFAULT_MONITOR@";

		meter->pa_stream = pa_stream_new (c, stream_name, &ss, NULL);
		if (meter->pa_stream == NULL) {
			g_warning ("Failed to create PulseAudio stream: %s",
				   pa_strerror (pa_context_errno (c)));
			return;
		}

		pa_stream_set_read_callback (meter->pa_stream, stream_read_cb, meter);
		if (pa_stream_connect_record (meter->pa_stream, device, &attr,
					      PA_STREAM_ADJUST_LATENCY |
					      PA_STREAM_DONT_INHIBIT_AUTO_SUSPEND) < 0) {
			g_warning ("Failed to connect PulseAudio record stream: %s",
				   pa_strerror (pa_context_errno (c)));
			pa_stream_set_read_callback (meter->pa_stream, NULL, NULL);
			pa_stream_unref (meter->pa_stream);
			meter->pa_stream = NULL;
		}
		break;
	}
	case PA_CONTEXT_FAILED:
	case PA_CONTEXT_TERMINATED:
		if (meter->pa_stream != NULL) {
			pa_stream_set_read_callback (meter->pa_stream, NULL, NULL);
			pa_stream_unref (meter->pa_stream);
			meter->pa_stream = NULL;
		}
		if (state == PA_CONTEXT_FAILED) {
			g_warning ("PulseAudio connection failed: %s",
				   pa_strerror (pa_context_errno (c)));
		}
		break;
	default:
		break;
	}
}

static void
open_sound (vumeter *meter)
{
	pa_mainloop_api *api;
	const char *app_name = meter->record ? "Recording Level Meter" : "Volume Meter";

	meter->pa_ml = pa_glib_mainloop_new (g_main_context_default ());
	if (meter->pa_ml == NULL) {
		g_warning ("Failed to create PulseAudio GLib mainloop");
		return;
	}

	api = pa_glib_mainloop_get_api (meter->pa_ml);
	meter->pa_ctx = pa_context_new (api, app_name);
	if (meter->pa_ctx == NULL) {
		g_warning ("Failed to create PulseAudio context");
		pa_glib_mainloop_free (meter->pa_ml);
		meter->pa_ml = NULL;
		return;
	}

	pa_context_set_state_callback (meter->pa_ctx, context_state_cb, meter);
	if (pa_context_connect (meter->pa_ctx, server_host, PA_CONTEXT_NOFLAGS, NULL) < 0) {
		g_warning ("Cannot connect to PulseAudio server: %s",
			   pa_strerror (pa_context_errno (meter->pa_ctx)));
		pa_context_set_state_callback (meter->pa_ctx, NULL, NULL);
		pa_context_unref (meter->pa_ctx);
		meter->pa_ctx = NULL;
		pa_glib_mainloop_free (meter->pa_ml);
		meter->pa_ml = NULL;
	}
}

static void
close_sound (vumeter *meter)
{
	if (meter->pa_stream != NULL) {
		pa_stream_set_read_callback (meter->pa_stream, NULL, NULL);
		pa_stream_disconnect (meter->pa_stream);
		pa_stream_unref (meter->pa_stream);
		meter->pa_stream = NULL;
	}
	if (meter->pa_ctx != NULL) {
		pa_context_set_state_callback (meter->pa_ctx, NULL, NULL);
		pa_context_disconnect (meter->pa_ctx);
		pa_context_unref (meter->pa_ctx);
		meter->pa_ctx = NULL;
	}
	if (meter->pa_ml != NULL) {
		pa_glib_mainloop_free (meter->pa_ml);
		meter->pa_ml = NULL;
	}
}

static gboolean
update_display (gpointer data)
{
	vumeter *meter = (vumeter *) data;

	if (!meter->active) {
		if (meter->l_level > 0.0 || meter->r_level > 0.0) {
			meter->l_level = (meter->l_level > 0.1) ? meter->l_level - 0.1 : 0.0;
			meter->r_level = (meter->r_level > 0.1) ? meter->r_level - 0.1 : 0.0;
			led_bar_light_percent (dial[0], (gfloat) meter->l_level);
			led_bar_light_percent (dial[1], (gfloat) meter->r_level);
		}
	}
	meter->active = FALSE;

	return TRUE;
}

int
main (int argc,
      char *argv[])
{
	GnomeClient *client;
	GtkWidget *hbox;
	GtkWidget *frame;
	vumeter *meter;
	guint decay_id;
	int i;
	gint session_xpos = -1;
	gint session_ypos = -1;
	gint orient = 0;
	gint record = 0;

	struct poptOption options[] =
	{
		{ NULL, 'x', POPT_ARG_INT, NULL, 0,
		  N_("Specify the X position of the meter."),
		  N_("X-Position") },
		{ NULL, 'y', POPT_ARG_INT, NULL, 0,
		  N_("Specify the Y position of the meter."),
		  N_("Y-Position") },
		{ NULL, 's', POPT_ARG_STRING, NULL, 0,
		  N_("Connect to the sound server on this host."),
		  N_("Sound Server Host") },
		{ NULL, 'v', POPT_ARG_NONE, NULL, 0,
		  N_("Open a vertical version of the meter."), NULL },
		{ NULL, 'r', POPT_ARG_NONE, NULL, 0,
		  N_("Act as recording level meter."), NULL },
		{ NULL, '\0', 0, NULL, 0, NULL, NULL }
	};

	options[0].arg = &session_xpos;
	options[1].arg = &session_ypos;
	options[2].arg = &server_host;
	options[3].arg = &orient;
	options[4].arg = &record;

	bindtextdomain (GETTEXT_PACKAGE, GNOMELOCALEDIR);
	bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
	textdomain (GETTEXT_PACKAGE);
	gnome_init_with_popt_table ("vumeter", VERSION, argc, argv, options,
				    0, NULL);

	meter = g_new0 (vumeter, 1);
	meter->record = (record != 0);

	client = gnome_master_client ();
	if (client != NULL) {
		g_object_ref_sink (client);
		g_signal_connect (G_OBJECT (client), "save_yourself",
				  G_CALLBACK (save_state), argv[0]);
		g_signal_connect (G_OBJECT (client), "die",
				  G_CALLBACK (gtk_main_quit), argv[0]);
	}

	window = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	gnome_window_icon_set_from_file (GTK_WINDOW (window),
					 GNOME_ICONDIR "/gnome-vumeter.png");
	gtk_window_set_title (GTK_WINDOW (window),
			      (record ? _("Recording level") : _("Volume Meter")));
	if (session_xpos >= 0 && session_ypos >= 0) {
		gtk_window_move (GTK_WINDOW (window), session_xpos, session_ypos);
	}

	g_signal_connect (G_OBJECT (window), "destroy",
			  G_CALLBACK (gtk_main_quit), NULL);

	frame = gtk_frame_new (NULL);
	gtk_frame_set_shadow_type (GTK_FRAME (frame), GTK_SHADOW_IN);
	gtk_container_set_border_width (GTK_CONTAINER (frame), 4);
	gtk_container_add (GTK_CONTAINER (window), frame);

	if (!orient) {
		hbox = gtk_vbox_new (FALSE, 5);
	} else {
		hbox = gtk_hbox_new (FALSE, 5);
	}

	gtk_container_set_border_width (GTK_CONTAINER (hbox), 5);
	gtk_container_add (GTK_CONTAINER (frame), hbox);

	for (i = 0; i < 2; i++) {
		dial[i] = led_bar_new (25, orient);
		gtk_box_pack_start (GTK_BOX (hbox), dial[i], FALSE, FALSE, 0);
	}

	gtk_widget_show_all (window);
	open_sound (meter);
	decay_id = g_timeout_add (100, update_display, meter);

	gtk_main ();

	g_source_remove (decay_id);
	close_sound (meter);
	if (client != NULL) {
		g_object_unref (client);
	}
	g_free (meter);

	return 0;
}
