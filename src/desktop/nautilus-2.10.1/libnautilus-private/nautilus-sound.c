/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*-

   nautilus-sound.c: play sound previews
 
   Copyright (C) 2000 Eazel, Inc.

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License as
   published by the Free Software Foundation; either version 2 of the
   License, or (at your option) any later version.
  
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   General Public License for more details.
  
   You should have received a copy of the GNU General Public
   License along with this program; if not, write to the
   Free Software Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.
  
   Authors: Andy Hertzfeld <andy@eazel.com>
*/

#include <config.h>
#include "nautilus-sound.h"

#include <gst/gst.h>

static GstElement *player;

static gboolean
gstreamer_ready (void)
{
	static gsize result;

	if (g_once_init_enter (&result)) {
		g_once_init_leave (&result, gst_init_check (NULL, NULL, NULL) ? 1 : 2);
	}
	return result == 1;
}

/* Tells whether GStreamer can play the URI: it has playbin and a source for the URI's scheme. */
gboolean
nautilus_sound_can_play (const char *uri)
{
	GstElementFactory *factory;
	char *scheme;
	gboolean result;

	if (!gstreamer_ready ()) {
		return FALSE;
	}

	factory = gst_element_factory_find ("playbin");
	if (factory == NULL) {
		return FALSE;
	}
	gst_object_unref (factory);

	scheme = g_uri_parse_scheme (uri);
	result = scheme != NULL && gst_uri_protocol_is_supported (GST_URI_SRC, scheme);
	g_free (scheme);
	return result;
}

static gboolean
bus_callback (GstBus *bus, GstMessage *message, gpointer data)
{
	switch (GST_MESSAGE_TYPE (message)) {
	case GST_MESSAGE_EOS:
	case GST_MESSAGE_ERROR:
		nautilus_sound_stop ();
		break;
	default:
		break;
	}
	return TRUE;
}

void
nautilus_sound_play (const char *uri)
{
	GstBus *bus;

	nautilus_sound_stop ();
	if (!nautilus_sound_can_play (uri)) {
		return;
	}

	player = gst_element_factory_make ("playbin", "nautilus-sound-preview");
	if (player == NULL) {
		return;
	}
	g_object_set (player, "uri", uri, NULL);

	bus = gst_element_get_bus (player);
	gst_bus_add_watch (bus, bus_callback, NULL);
	gst_object_unref (bus);

	gst_element_set_state (player, GST_STATE_PLAYING);
}

void
nautilus_sound_stop (void)
{
	GstBus *bus;

	if (player == NULL) {
		return;
	}

	gst_element_set_state (player, GST_STATE_NULL);
	bus = gst_element_get_bus (player);
	gst_bus_remove_watch (bus);
	gst_object_unref (bus);
	gst_object_unref (player);
	player = NULL;
}
