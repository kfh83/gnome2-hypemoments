#include <config.h>

#include "gsm-sound.h"

#include <libgnome/libgnome.h>

/* The longest time that logging out waits for the logout sound, in milliseconds */
#define LONGEST_WAIT 5000

void
gsm_sound_login (void)
{
  gnome_triggers_do (NULL, NULL, "gnome-2", "login", NULL);
}

void
gsm_sound_logout (void)
{
  gnome_triggers_do (NULL, NULL, "gnome-2", "logout", NULL);
  gnome_sound_wait (LONGEST_WAIT);
}
