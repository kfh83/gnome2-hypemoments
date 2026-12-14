/* What GTK calls in a theme engine */
#ifndef THEME_ENGINE_H
#define THEME_ENGINE_H

#include <gmodule.h>
#include <gtk/gtk.h>

G_MODULE_EXPORT void         theme_init            (GTypeModule *module);
G_MODULE_EXPORT void         theme_exit            (void);
G_MODULE_EXPORT GtkRcStyle  *theme_create_rc_style (void);
G_MODULE_EXPORT const gchar *g_module_check_init   (GModule *module);

#endif
