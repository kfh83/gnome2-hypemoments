/* theme-link.h - Symlink prefix GTK themes into ~/.themes for system GTK 2. */

#ifndef GNOME_CC_THEME_LINK_H
#define GNOME_CC_THEME_LINK_H

#include <glib.h>

G_BEGIN_DECLS

void gnome_theme_ensure_gtk_link (const gchar *theme_name, const gchar *datadir);

G_END_DECLS

#endif /* GNOME_CC_THEME_LINK_H */
