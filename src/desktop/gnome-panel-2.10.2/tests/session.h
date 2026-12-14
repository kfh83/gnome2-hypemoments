/* Starting a whole panel in the test program, with the settings in setup.entries */
#ifndef SESSION_H
#define SESSION_H

#include "applet.h"
#include "panel-toplevel.h"

/* Warnings end the test, except those that contain the expected text. */
void session_start (int *argc, char ***argv, const char *expected_warning);
int session_run (void);

/* The only panel */
PanelToplevel *session_get_panel (void);

/* Runs the main loop until the function returns TRUE. Ends the test when that takes too long. */
void session_wait (gboolean (*is_done) (gconstpointer data), gconstpointer data);

/* Finds a window whose title or first label has the text, or NULL. */
GtkWidget *session_find_window (const char *text);

/* Finds a widget of the type below the container, or NULL. The text is that of its first label, or NULL for any. */
GtkWidget *session_find_widget (GtkWidget *container, GType type, const char *text);

/* Drops data on a widget as if a program had sent it. */
void session_drop (GtkWidget *widget, const char *target, const char *data);

#endif
