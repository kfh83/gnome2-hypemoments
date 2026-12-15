/* -*- mode: c; style: linux -*- */
/* -*- c-basic-offset: 2 -*- */

/* pipeline-tests.c
 * Copyright (C) 2002 Jan Schmidt
 *
 * Written by: Jan Schmidt <thaytan@mad.scientist.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA
 * 02111-1307, USA.
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <locale.h>
#include <string.h>
#include <gnome.h>
#include <glade/glade.h>
#include <gtk/gtk.h>
#include <gst/gst.h>

#include "pipeline-tests.h"

#define WID(s) glade_xml_get_widget (interface_xml, s)

typedef struct {
  GtkDialog *dialog;
  guint bus_watch_id;
  gboolean had_error;
  gchar *error_msg;
} TestPipelineContext;

static guint timeout_tag;
static GstElement *gst_test_pipeline;

static void pipeline_error_dlg (GtkWindow *parent,
                                GSTPPipelineDescription *pipeline_desc,
                                const gchar *detail);

/* User responded in the dialog */
static void
user_test_pipeline_response (GtkDialog *widget, gint response_id,
                             GladeXML *dialog)
{
  /* Close the window causing the test to end */
  gtk_widget_hide (GTK_WIDGET (widget));
}

/* Timer timeout has occurred */
static gboolean
user_test_pipeline_timeout (gpointer data)
{
  gtk_progress_bar_pulse (GTK_PROGRESS_BAR (data));
  return TRUE;
}

static gboolean
bus_watch_cb (GstBus *bus, GstMessage *message, gpointer data)
{
  TestPipelineContext *ctx = (TestPipelineContext *) data;

  switch (GST_MESSAGE_TYPE (message)) {
    case GST_MESSAGE_ERROR: {
      GError *err = NULL;
      gst_message_parse_error (message, &err, NULL);
      ctx->had_error = TRUE;
      if (err != NULL) {
        g_free (ctx->error_msg);
        ctx->error_msg = g_strdup (err->message);
        g_error_free (err);
      }
      ctx->bus_watch_id = 0;
      if (ctx->dialog != NULL) {
        gtk_dialog_response (ctx->dialog, GTK_RESPONSE_CANCEL);
      }
      return FALSE;
    }
    case GST_MESSAGE_EOS:
      ctx->bus_watch_id = 0;
      if (ctx->dialog != NULL) {
        gtk_dialog_response (ctx->dialog, GTK_RESPONSE_OK);
      }
      return FALSE;
    default:
      break;
  }

  return TRUE;
}

/* Build the pipeline */
static gboolean
build_test_pipeline (GSTPPipelineDescription *pipeline_desc, gchar **error_detail)
{
  gboolean return_val = FALSE;
  GError *error = NULL;
  gchar *test_pipeline_str = NULL;
  gchar *full_pipeline_str = NULL;
  const gchar *in_between = NULL;

  switch (pipeline_desc->test_type) {
    case TEST_PIPE_AUDIOSINK:
      test_pipeline_str = gstp_gconf_get_string ("default/audiosink");
      if (test_pipeline_str == NULL || *test_pipeline_str == '\0') {
        g_free (test_pipeline_str);
        test_pipeline_str = g_strdup ("autoaudiosink");
      }
      break;
    case TEST_PIPE_VIDEOSINK:
      test_pipeline_str = gstp_gconf_get_string ("default/videosink");
      if (test_pipeline_str == NULL || *test_pipeline_str == '\0') {
        g_free (test_pipeline_str);
        test_pipeline_str = g_strdup ("autovideosink");
      }
      break;
    case TEST_PIPE_SUPPLIED:
      test_pipeline_str = g_strdup (pipeline_desc->test_pipe);
      break;
  }

  if (test_pipeline_str == NULL || pipeline_desc->pipeline == NULL) {
    g_free (test_pipeline_str);
    return FALSE;
  }

  if (pipeline_desc->type == PIPE_TYPE_AUDIOSINK ||
      pipeline_desc->type == PIPE_TYPE_AUDIOSRC) {
    in_between = "audioconvert ! audioresample";
  } else {
    in_between = "videoconvert";
  }

  switch (pipeline_desc->type) {
    case PIPE_TYPE_AUDIOSINK:
    case PIPE_TYPE_VIDEOSINK:
      full_pipeline_str = g_strdup_printf ("%s ! %s ! %s",
          test_pipeline_str, in_between, pipeline_desc->pipeline);
      break;
    case PIPE_TYPE_AUDIOSRC:
    case PIPE_TYPE_VIDEOSRC:
      full_pipeline_str = g_strdup_printf ("%s ! %s ! %s",
          pipeline_desc->pipeline, in_between, test_pipeline_str);
      break;
  }

  g_free (test_pipeline_str);

  if (full_pipeline_str != NULL) {
    gst_test_pipeline = gst_parse_launch (full_pipeline_str, &error);
    if (error != NULL) {
      if (error_detail != NULL)
        *error_detail = g_strdup (error->message);
      g_error_free (error);
      if (gst_test_pipeline != NULL) {
        gst_object_unref (gst_test_pipeline);
        gst_test_pipeline = NULL;
      }
    } else if (gst_test_pipeline != NULL) {
      return_val = TRUE;
    }

    g_free (full_pipeline_str);
  }

  return return_val;
}

static void
pipeline_error_dlg (GtkWindow *parent,
                    GSTPPipelineDescription *pipeline_desc,
                    const gchar *detail)
{
  gchar *errstr;

  if (detail != NULL && *detail != '\0') {
    errstr = g_strdup_printf (_("Failed to construct test pipeline for '%s': %s"),
                              _(pipeline_desc->name), detail);
  } else {
    errstr = g_strdup_printf (_("Failed to construct test pipeline for '%s'"),
                              _(pipeline_desc->name));
  }

  if (parent == NULL) {
    g_print ("%s\n", errstr);
  } else {
    GtkWidget *dialog = gtk_message_dialog_new (parent,
                                                GTK_DIALOG_DESTROY_WITH_PARENT,
                                                GTK_MESSAGE_ERROR,
                                                GTK_BUTTONS_CLOSE,
                                                "%s", errstr);
    gtk_dialog_run (GTK_DIALOG (dialog));
    gtk_widget_destroy (dialog);
  }
  g_free (errstr);
}

/* Construct and iterate the pipeline. Use the indicated parent
   for any user interaction window.
*/
void
user_test_pipeline (GladeXML *interface_xml,
                    GtkWindow *parent,
                    GSTPPipelineDescription *pipeline_desc)
{
  GtkDialog *dialog = NULL;
  GstBus *bus = NULL;
  TestPipelineContext ctx;
  gchar *build_error = NULL;
  gulong response_handler = 0;

  memset (&ctx, 0, sizeof (ctx));
  gst_test_pipeline = NULL;

  /* Build the pipeline */
  if (!build_test_pipeline (pipeline_desc, &build_error)) {
    pipeline_error_dlg (parent, pipeline_desc, build_error);
    g_free (build_error);
    return;
  }

  /* Setup the 'click ok when done' dialog */
  if (parent != NULL) {
    dialog = GTK_DIALOG (WID ("test_pipeline"));
    gtk_window_set_modal (GTK_WINDOW (dialog), TRUE);
    gtk_window_set_transient_for (GTK_WINDOW (dialog), parent);
    response_handler = g_signal_connect (G_OBJECT (dialog), "response",
                                         G_CALLBACK (user_test_pipeline_response),
                                         interface_xml);
  }

  ctx.dialog = dialog;
  bus = gst_element_get_bus (gst_test_pipeline);
  if (bus != NULL) {
    ctx.bus_watch_id = gst_bus_add_watch (bus, bus_watch_cb, &ctx);
    gst_object_unref (bus);
  }

  /* Start the pipeline */
  if (gst_element_set_state (gst_test_pipeline, GST_STATE_PLAYING) ==
      GST_STATE_CHANGE_FAILURE) {
    if (ctx.bus_watch_id != 0) {
      g_source_remove (ctx.bus_watch_id);
      ctx.bus_watch_id = 0;
    }
    if (dialog != NULL && response_handler != 0) {
      g_signal_handler_disconnect (G_OBJECT (dialog), response_handler);
    }
    gst_element_set_state (gst_test_pipeline, GST_STATE_NULL);
    gst_object_unref (gst_test_pipeline);
    gst_test_pipeline = NULL;
    pipeline_error_dlg (parent, pipeline_desc, NULL);
    return;
  }

  /* Show the dialog */
  if (dialog != NULL) {
    gtk_window_present (GTK_WINDOW (dialog));
    timeout_tag = g_timeout_add (50, user_test_pipeline_timeout,
                                 WID ("test_pipeline_progress"));
    gtk_dialog_run (GTK_DIALOG (dialog));
    g_source_remove (timeout_tag);
    timeout_tag = 0;
    gtk_widget_hide (GTK_WIDGET (dialog));
    if (response_handler != 0) {
      g_signal_handler_disconnect (G_OBJECT (dialog), response_handler);
    }
  } else {
    gboolean busy;
    gint secs = 0, max_secs = 5; /* No parent dialog, run in limited test mode */
    do {
      secs++;
      g_print (".");
      g_usleep (1000000);
      busy = (secs < max_secs);
    } while (busy);
  }

  if (ctx.bus_watch_id != 0) {
    g_source_remove (ctx.bus_watch_id);
    ctx.bus_watch_id = 0;
  }

  if (gst_test_pipeline != NULL) {
    gst_element_set_state (gst_test_pipeline, GST_STATE_NULL);
    gst_object_unref (gst_test_pipeline);
    gst_test_pipeline = NULL;
  }

  if (ctx.had_error) {
    pipeline_error_dlg (parent, pipeline_desc, ctx.error_msg);
  }
  g_free (ctx.error_msg);
}
