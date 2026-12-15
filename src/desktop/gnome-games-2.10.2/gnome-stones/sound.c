/* -*- mode:C; indent-tabs-mode:t; tab-width:8; c-basic-offset:2; -*- */

/* gnome-stones - sound.c
 *
 * Time-stamp: <2004/07/18 16:06:47 callum>
 *
 * Copyright (C) 2001 Michal Benes
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include <gnome.h>
#include "sound.h"

/* Sound is disabled until replacement samples are available. */

gboolean sound_enabled = TRUE;

gboolean
get_sound_enabled (void)
{
  return sound_enabled;
}

void
set_sound_enabled (gboolean value)
{
  sound_enabled = value;
  if (! sound_enabled)
    stop_title_music ();
}

void
sound_init (void)
{
}

void
sound_close (void)
{
}

void
sound_play (gint sound_id)
{
}


gint
sound_register (char *name)
{
  return -1;
}


void
play_title_music (void)
{
}

void
stop_title_music (void)
{
}




/* Local Variables: */
/* mode:c */
/* eval:(load-library "time-stamp") */
/* eval:(make-local-variable 'write-file-hooks) */
/* eval:(add-hook 'write-file-hooks 'time-stamp) */
/* eval:(setq time-stamp-format '(time-stamp-yyyy/mm/dd time-stamp-hh:mm:ss user-login-name)) */
/* End: */
