/*
 * panel-run-completion.h: command and file name completion for the run dialog
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 */

#ifndef __PANEL_RUN_COMPLETION_H__
#define __PANEL_RUN_COMPLETION_H__

#include <glib.h>

G_BEGIN_DECLS

typedef struct _PanelRunCompletion PanelRunCompletion;

PanelRunCompletion *panel_run_completion_new  (void);
void                panel_run_completion_free (PanelRunCompletion *completion);

/* Returns the longest text that every program and file starting with text
 * has in common, or NULL when nothing starts with text. Relative names are
 * looked up in the home folder. Free the result with g_free().
 */
char *panel_run_completion_complete (PanelRunCompletion *completion,
				     const char         *text);

G_END_DECLS

#endif /* __PANEL_RUN_COMPLETION_H__ */
