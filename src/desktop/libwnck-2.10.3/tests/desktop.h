/* The test plays the window manager and the programs whose windows libwnck shows. It needs a display of its own. */
#ifndef DESKTOP_H
#define DESKTOP_H

#include <gdk/gdkx.h>
#include <gtk/gtk.h>
#include <libwnck/libwnck.h>
#include <libwnck/class-group.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <string.h>

/* Starts GTK+ and the desktop, which has two workspaces and no windows. */
WnckScreen *desktop_start(int *argc, char ***argv);

/* Lets libwnck and the widgets see every change made so far. */
void desktop_settle(void);

/* The connection of the window manager and the programs */
Display *desktop_display(void);

Window desktop_add_window(const char *title, const char *res_class);
void desktop_remove_window(Window window);
/* Removes all windows. */
void desktop_clear(void);

/* Each sets a property of a window, or of the root window for None. */
void desktop_set_cardinals(Window window, const char *property, const long *values, gint32 count);
void desktop_set_cardinal(Window window, const char *property, long value);
/* Ends with NULL. */
void desktop_set_atoms(Window window, const char *property, ...) G_GNUC_NULL_TERMINATED;
void desktop_set_active(Window window);

/* Returns whether the window manager got this request since the last call. */
gboolean desktop_got_request(const char *message);

#endif
