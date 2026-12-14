/* -*- Mode: C; c-file-style: "gnu"; indent-tabs-mode: nil; c-basic-offset: 2; -*- */
/*
 * Copyright (C) 1999, 2000 Red Hat, Inc.
 * All rights reserved.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with the Gnome Library; see the file COPYING.  If not,
 * write to the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */
/*
  @NOTATION@
 */

#include <config.h>

/* needed for sigaction and friends under 'gcc -ansi -pedantic' on 
 * GNU/Linux */
#ifndef _GNU_SOURCE
#  define _GNU_SOURCE 1
#endif
#include <sys/types.h>
#include <sys/wait.h>

#include <stdlib.h>
#include <unistd.h>
#include <libgnome/libgnome.h>
#include <libgnomeui/libgnomeui.h>
#include <signal.h>
#include <string.h>
#include <stdio.h>

/* Must be before all other gnome includes!! */
#include "gnome-i18nP.h"

enum {
  RESPONSE_CLOSE,
  RESPONSE_BUG_BUDDY,
  RESPONSE_DEBUG,
  RESPONSE_RESTART
};

/* Run a program on the process that crashed, and wait for it */
static void
run_on_program (const char *path, const char *appname,
                const char *app_version, gboolean sm_disable)
{
  char *args[6];
  int i = 0;
  GError *error = NULL;

  args[i++] = g_strdup (path);
  args[i++] = g_strconcat ("--appname=", appname, NULL);
  args[i++] = g_strdup_printf ("--pid=%d", (int) getppid ());
  if (app_version != NULL)
    args[i++] = g_strconcat ("--package-ver=", app_version, NULL);
  if (sm_disable)
    args[i++] = g_strdup ("--sm-disable");
  args[i] = NULL;

  if (!g_spawn_sync (NULL, args, NULL, G_SPAWN_CHILD_INHERITS_STDIN,
                     NULL, NULL, NULL, NULL, NULL, &error))
    {
      g_warning ("Couldn't run %s: %s", path, error->message);
      g_error_free (error);
    }

  while (i > 0)
    g_free (args[--i]);
}

int main(int argc, char *argv[])
{
  GtkWidget *mainwin;
  gchar* msg;
  struct sigaction sa;
  poptContext ctx;
  const char **args;
  const char *app_version = NULL;
  int res;
  gchar *appname;
  gchar *bug_buddy_path = NULL;
  const char *debugger = NULL;
  gchar *debugger_path = NULL;
  gchar *app_path = NULL;
  
  int bb_sm_disable = 0;

  /* We do this twice to make sure we don't start running ourselves... :) */
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = SIG_IGN;
  sigaction(SIGSEGV, &sa, NULL);


  bindtextdomain (GETTEXT_PACKAGE, GNOMEUILOCALEDIR);
  textdomain (GETTEXT_PACKAGE);

  /* in case gnome-session is segfaulting :-) */
  gnome_client_disable_master_connection();
  
  gnome_init_with_popt_table("gnome_segv2", VERSION, argc, argv, NULL, 0, &ctx);

  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = SIG_IGN;
  sigaction(SIGSEGV, &sa, NULL);

  args = poptGetArgs(ctx);
  if (args && args[0] && args[1])
    {
      char *base = g_path_get_basename (args[0]);
      gsize bytes_read;
      gsize bytes_written;
      const char *utfstr = g_strsignal (atoi (args[1]));
      char *progstr = g_locale_to_utf8 (args[0], -1, &bytes_read, &bytes_written, NULL);
      
      if (strcmp(base, "gnome-session") == 0)
        {
          msg = g_strdup_printf(_("The GNOME Session Manager (process %d) has crashed\n"
                                  "due to a fatal error (%s).\n"
                                  "When you close this dialog, all applications will close "
                                  "and your session will exit.\n"
                                  "Please save all your files before closing this dialog."),
                                getppid(), utfstr);
          bb_sm_disable = 1;
        }
      else
        {
          char *title;
          title =  g_markup_printf_escaped(_("The Application \"%s\" has quit unexpectedly."), 
                                   progstr ? progstr : args[0]);
          if (g_getenv ("GNOME_HACKER") != NULL)
           {
              char *procstr;
              procstr = g_strdup_printf (_("process %d: %s"),getppid(), utfstr);
              msg = g_strdup_printf("<span weight=\"bold\" size=\"larger\">%s</span>\n%s\n%s",title, procstr, _("You can inform the developers of what happened to help them fix it.  Or you can restart the application right now."));
              g_free (procstr);
           }
         else
           {
              msg = g_strdup_printf("<span weight=\"bold\" size=\"larger\">%s</span>\n\n%s", title, _("You can inform the developers of what happened to help them fix it.  Or you can restart the application right now."));
           }
         g_free (title);
        }

      g_free(progstr);
      g_free(base);
      if(args[2])
	app_version = args[2];
    }
  else
    {
      gsize bytes_read;
      gsize bytes_written;
      gchar* localestr=g_locale_from_utf8(_("Usage: gnome_segv2 appname signum\n"),-1,&bytes_read,&bytes_written,NULL);
      if (localestr)
        fputs(localestr, stderr);
      g_free(localestr);
      return 1;
    }
  appname = g_strdup(args[0]);
  mainwin = gtk_message_dialog_new (NULL, GTK_DIALOG_MODAL,
                                    GTK_MESSAGE_ERROR,
                                    GTK_BUTTONS_NONE,
                                    NULL);
  gtk_message_dialog_set_markup (GTK_MESSAGE_DIALOG (mainwin), msg);
  gtk_dialog_set_default_response (GTK_DIALOG (mainwin), GTK_RESPONSE_CLOSE);
  g_free(msg);

  app_path = g_find_program_in_path (appname);
  if (app_path != NULL)
    {
      gtk_dialog_add_button (GTK_DIALOG(mainwin), _("_Restart Application"),
                             RESPONSE_RESTART); 
    }

  gtk_dialog_add_button (GTK_DIALOG(mainwin),
			 GTK_STOCK_CLOSE,
                         RESPONSE_CLOSE);
  
  bug_buddy_path = g_find_program_in_path ("bug-buddy");
  if (bug_buddy_path != NULL)
    {
      gtk_dialog_add_button (GTK_DIALOG(mainwin),
                            _("_Inform Developers"),
                            RESPONSE_BUG_BUDDY);
    }

  debugger = g_getenv("GNOME_DEBUGGER");
  if (debugger && strlen(debugger)>0)
  {
    debugger_path = g_find_program_in_path (debugger);
    if (debugger_path != NULL)
      {
        gtk_dialog_add_button(GTK_DIALOG(mainwin),
                              _("_Debug"),
                              RESPONSE_DEBUG);
      }
  }
  
  res = gtk_dialog_run(GTK_DIALOG(mainwin));

  if (res == RESPONSE_RESTART && (app_path != NULL))
    {
      char *restart_args[] = { app_path, NULL };

      g_spawn_async (NULL, restart_args, NULL, 0, NULL, NULL, NULL, NULL);
    }


  if (res == RESPONSE_BUG_BUDDY && (bug_buddy_path != NULL))
    {
      g_setenv ("BUG_BUDDY_GNOME_VERSION", "2.0 (" VERSION ")", TRUE);
      run_on_program (bug_buddy_path, appname, app_version, bb_sm_disable);
    }
  else if (res == RESPONSE_DEBUG || (res == RESPONSE_BUG_BUDDY && (bug_buddy_path == NULL)))
    {
      run_on_program (debugger_path, appname, app_version, bb_sm_disable);
    }

  return 0;
}
