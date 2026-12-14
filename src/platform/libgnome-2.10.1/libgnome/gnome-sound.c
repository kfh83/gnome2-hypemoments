/*
 * Copyright (C) 1997-1998 Stuart Parmenter and Elliot Lee
 * All rights reserved.
 *
 * This file is part of the Gnome Library.
 *
 * The Gnome Library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Gnome Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with the Gnome Library; see the file COPYING.LIB.  If not,
 * write to the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */
/*
  @NOTATION@
 */

#include "config.h"

#include <string.h>

#include <gconf/gconf-client.h>

#ifdef HAVE_CANBERRA
#include <canberra.h>
#endif

#include "libgnome.h"
#include "gnome-gconfP.h"
#include "gnome-sound.h"
#include "gnome-soundP.h"

static gboolean sound_enabled = FALSE;

#ifdef HAVE_CANBERRA
static ca_context *context = NULL;

/* Connects to the sound system when the first sound plays. */
static ca_context *
get_context (void)
{
	if (!sound_enabled)
		return NULL;

	if (context == NULL && ca_context_create (&context) == CA_SUCCESS) {
		GnomeProgram *program = gnome_program_get ();

		if (program != NULL)
			ca_context_change_props (context,
						 CA_PROP_APPLICATION_ID, gnome_program_get_app_id (program),
						 CA_PROP_APPLICATION_NAME, gnome_program_get_human_readable_name (program),
						 NULL);
	}

	return context;
}
#endif

/**
 * gnome_sound_sample_load:
 * @sample_name: The name of the sample.
 * @filename: The filename where the audio is stored.
 *
 * This loaded a sample into the ESounD server, which GNOME no longer uses. Use
 * gnome_sound_play() to play a file.
 *
 * Returns: %-1, because there is no server to load the sample.
 */
int
gnome_sound_sample_load(const char *sample_name, const char *filename)
{
	return -1;
}

/**
 * gnome_sound_play:
 * @filename: File containing the sound sample.
 *
 * Plays the audio stored in @filename, if possible. Fail quietly if playing is
 * not possible (due to missing sound support or for other reasons). The
 * function returns while the sound is still playing.
 */
void
gnome_sound_play (const char * filename)
{
#ifdef HAVE_CANBERRA
	ca_context *c;

	g_return_if_fail (filename != NULL);

	c = get_context ();
	if (c != NULL)
		ca_context_play (c, 0, CA_PROP_MEDIA_FILENAME, filename, NULL);
#endif
}

/* Whether the user wants sounds on events. */
gboolean
_gnome_sound_events_enabled (void)
{
	GConfClient *client;
	gboolean enabled;

	/* Sound is only enabled once the program is initialized, and GConf needs that. */
	if (!sound_enabled || gnome_program_get () == NULL || gnome_user_dir_get () == NULL)
		return FALSE;

	gnome_gconf_lazy_init ();
	client = gconf_client_get_default ();
	enabled = gconf_client_get_bool (client, "/desktop/gnome/sound/event_sounds", NULL);
	g_object_unref (client);

	return enabled;
}

/* Reads the sound of an event from a sound list. Returns FALSE when the list
 * doesn't have the event. */
static gboolean
read_sound_list (const char *list, const char *event, char **sound)
{
	char *path;
	gboolean found;

	path = g_strdup_printf ("=%s=%s", list, event);
	found = gnome_config_has_section (path);
	g_free (path);

	if (found) {
		path = g_strdup_printf ("=%s=%s/file", list, event);
		*sound = gnome_config_get_string (path);
		g_free (path);
	}

	return found;
}

/* Plays the sound that the user or the desktop has set for an event. The name
 * is the sound list and the event in it, such as "gnome-2/warning". */
void
_gnome_sound_play_event (const char *name)
{
	const char *event;
	char *list_name, *list, *sound = NULL;
	gboolean found;

	event = strchr (name, '/');
	if (event == NULL || strchr (event + 1, '/') != NULL || !_gnome_sound_events_enabled ())
		return;

	list_name = g_strdup_printf ("sound/events/%.*s.soundlist", (int) (event - name), name);
	event++;

	/* An event in the user's list without a file is one the user has silenced. */
	list = g_build_filename (gnome_user_dir_get (), list_name, NULL);
	found = read_sound_list (list, event, &sound);
	g_free (list);

	if (!found) {
		list = gnome_program_locate_file (NULL, GNOME_FILE_DOMAIN_CONFIG, list_name, TRUE, NULL);
		if (list != NULL)
			read_sound_list (list, event, &sound);
		g_free (list);
	}
	g_free (list_name);

	if (sound != NULL && *sound != '\0') {
		char *file = gnome_program_locate_file (NULL, GNOME_FILE_DOMAIN_SOUND, sound, TRUE, NULL);

		if (file != NULL)
			gnome_sound_play (file);
		g_free (file);
	}
	g_free (sound);
}

/**
 * gnome_sound_init:
 * @hostname: Ignored. It named the host of the ESounD server, which GNOME no
 * longer uses.
 *
 * Lets this program play sounds.
 */
void
gnome_sound_init(const char *hostname)
{
	sound_enabled = TRUE;
}

/** 
 * gnome_sound_shutdown:
 *
 * Shuts down the gnome sound support. This stops the sounds that are playing.
 */
void
gnome_sound_shutdown(void)
{
#ifdef HAVE_CANBERRA
	if (context != NULL)
		ca_context_destroy (context);
	context = NULL;
#endif
	sound_enabled = FALSE;
}

/** 
 * gnome_sound_connection_get:
 *
 * This returned the connection to the ESounD server, which GNOME no longer
 * uses.
 *
 * Returns: %-1, because there is no connection.
 **/
int
gnome_sound_connection_get (void)
{
	return -1;
}
