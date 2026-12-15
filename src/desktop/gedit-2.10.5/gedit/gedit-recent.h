#ifndef __GEDIT_RECENT_H__
#define __GEDIT_RECENT_H__

#include <gtk/gtk.h>
#include <bonobo/bonobo-ui-component.h>

GtkRecentManager *gedit_recent_get_manager (void);
void              gedit_recent_init (void);
void              gedit_recent_set_limit (gint limit);
gint              gedit_recent_get_limit (void);
void              gedit_recent_add (const gchar *uri);
void              gedit_recent_remove (const gchar *uri);

GtkWidget        *gedit_recent_create_menu (void);
void              gedit_recent_attach_bonobo_ui (BonoboUIComponent *ui_component,
						 const gchar       *path,
						 GObject           *owner);

#endif
