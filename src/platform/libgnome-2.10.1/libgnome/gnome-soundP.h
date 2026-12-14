/* Sound functions for other files of libgnome. */
#ifndef GNOME_SOUNDP_H
#define GNOME_SOUNDP_H

#include <glib.h>

gboolean	_gnome_sound_events_enabled	(void);
void		_gnome_sound_play_event		(const char *name);

#endif /* GNOME_SOUNDP_H */
