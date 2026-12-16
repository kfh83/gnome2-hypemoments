/*
* gok-sound.c
*
* Copyright 2002 Sun Microsystems, Inc.,
* Copyright 2002 University Of Toronto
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
#include <config.h>
#endif

#include <gnome.h>
#include <libgnome/gnome-sound.h>
#include "gok-sound.h"
#include "gok-log.h"

/**
 * gok_sound_initialize:
 *
 * Initialises gok-sound.
 */
void gok_sound_initialize (void)
{
    gok_log_enter ();
    gnome_sound_init (NULL);
    gok_log_leave ();
}

/**
 * gok_sound_shutdown:
 *
 * Shuts down gok-sound and frees any loaded sounds.
 */
void gok_sound_shutdown (void)
{
    gok_log_enter ();
    gnome_sound_shutdown ();
    gok_log_leave ();
}

/**
 * gok_sound_play:
 * @soundfile: The sound file to play.
 *
 * Plays the sound file @soundfile.
 */
void gok_sound_play (gchar *soundfile)
{
    gok_log_enter ();

    if (soundfile != NULL)
    {
        gok_log ("Playing soundfile %s", soundfile);
        gnome_sound_play (soundfile);
    }

    gok_log_leave ();
}
