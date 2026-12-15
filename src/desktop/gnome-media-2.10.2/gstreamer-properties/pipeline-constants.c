/* -*- mode: c; style: linux -*- */
/* -*- c-basic-offset: 2 -*- */

/* pipeline-constants.c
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

#include "gstreamer-properties-structs.h"
#include <gtk/gtk.h>
#include <glib/gi18n.h>

/* Test specified inputs for pipelines */
static gchar audiosink_test_pipe[] = "audiotestsrc wave=sine freq=512";
static gchar videosink_test_pipe[] = "videotestsrc is-live=true";

static gchar GSTPROPS_KEY_DEFAULT_VIDEOSINK[] = "default/videosink";
static gchar GSTPROPS_KEY_DEFAULT_VIDEOSRC[] = "default/videosrc";
static gchar GSTPROPS_KEY_DEFAULT_AUDIOSINK[] = "default/audiosink";
static gchar GSTPROPS_KEY_DEFAULT_AUDIOSRC[] = "default/audiosrc";

extern GSTPPipelineDescription audiosink_pipelines[];
extern GSTPPipelineDescription videosink_pipelines[];
extern GSTPPipelineDescription audiosrc_pipelines[];
extern GSTPPipelineDescription videosrc_pipelines[];

GSTPPipelineDescription audiosink_pipelines[] = {
	{PIPE_TYPE_AUDIOSINK, 0, N_("Autodetect"),
	 "autoaudiosink", FALSE, TEST_PIPE_SUPPLIED, audiosink_test_pipe, FALSE},
	{PIPE_TYPE_AUDIOSINK, 0, "PulseAudio Sound Server",
	 "pulsesink", FALSE, TEST_PIPE_SUPPLIED, audiosink_test_pipe, FALSE},
	{PIPE_TYPE_AUDIOSINK, 0, "ALSA - Advanced Linux Sound Architecture",
	 "alsasink", FALSE, TEST_PIPE_SUPPLIED, audiosink_test_pipe, FALSE},
	{PIPE_TYPE_AUDIOSINK, 0, N_("No Output (Fake Sink)"),
	 "fakesink", FALSE, TEST_PIPE_SUPPLIED, audiosink_test_pipe, FALSE},
	{PIPE_TYPE_AUDIOSINK, 0, N_("Custom"), NULL, TRUE, TEST_PIPE_SUPPLIED,
	 audiosink_test_pipe, TRUE}
};

GSTPPipelineDescription videosink_pipelines[] = {
	{PIPE_TYPE_VIDEOSINK, 0, N_("Autodetect"),
	 "autovideosink", FALSE, TEST_PIPE_SUPPLIED, videosink_test_pipe, FALSE},
	{PIPE_TYPE_VIDEOSINK, 0, "X Window System (X11/XShm/Xv)",
	 "xvimagesink", FALSE, TEST_PIPE_SUPPLIED, videosink_test_pipe, FALSE},
	{PIPE_TYPE_VIDEOSINK, 0, "X Window System (No Xv)",
	 "ximagesink", FALSE, TEST_PIPE_SUPPLIED, videosink_test_pipe, FALSE},
	{PIPE_TYPE_VIDEOSINK, 0, N_("No Output (Fake Sink)"),
	 "fakesink", FALSE, TEST_PIPE_SUPPLIED, videosink_test_pipe, FALSE},
	{PIPE_TYPE_VIDEOSINK, 0, N_("Custom"), NULL, TRUE, TEST_PIPE_SUPPLIED,
	 videosink_test_pipe, TRUE}
};

GSTPPipelineDescription audiosrc_pipelines[] = {
	{PIPE_TYPE_AUDIOSRC, 0, N_("Autodetect"),
	 "autoaudiosrc", FALSE, TEST_PIPE_AUDIOSINK, NULL, FALSE},
	{PIPE_TYPE_AUDIOSRC, 0, "PulseAudio Sound Server",
	 "pulsesrc", FALSE, TEST_PIPE_AUDIOSINK, NULL, FALSE},
	{PIPE_TYPE_AUDIOSRC, 0, "ALSA - Advanced Linux Sound Architecture",
	 "alsasrc", FALSE, TEST_PIPE_AUDIOSINK, NULL, FALSE},
	{PIPE_TYPE_AUDIOSRC, 0, N_("Test Sound"),
	 "audiotestsrc wave=sine freq=512", FALSE, TEST_PIPE_AUDIOSINK, NULL, FALSE},
	{PIPE_TYPE_AUDIOSRC, 0, N_("Silence"),
	 "audiotestsrc wave=silence is-live=true", FALSE, TEST_PIPE_AUDIOSINK, NULL, FALSE},
	{PIPE_TYPE_AUDIOSRC, 0, N_("Custom"), NULL, TRUE, TEST_PIPE_AUDIOSINK, NULL,
	 TRUE}
};

GSTPPipelineDescription videosrc_pipelines[] = {
	{PIPE_TYPE_VIDEOSRC, 0, "Video for Linux 2 (v4l2)",
	 "v4l2src", FALSE, TEST_PIPE_VIDEOSINK, NULL, FALSE},
	{PIPE_TYPE_VIDEOSRC, 0, N_("Test Input"),
	 "videotestsrc is-live=true", FALSE, TEST_PIPE_VIDEOSINK, NULL, FALSE},
	{PIPE_TYPE_VIDEOSRC, 0, N_("Custom"), NULL, TRUE, TEST_PIPE_VIDEOSINK, NULL,
	 TRUE}
};

GSTPPipelineEditor pipeline_editors[] = {
	/* audiosink pipelines */
	{
	 G_N_ELEMENTS(audiosink_pipelines),
	 (GSTPPipelineDescription *)(audiosink_pipelines), 0,
	 GSTPROPS_KEY_DEFAULT_AUDIOSINK,
	 "audiosink_optionmenu", "audiosink_pipeline_entry",
	 "audiosink_test_button",
	 NULL, NULL, NULL},
	/* videosink pipelines */
	{
	 G_N_ELEMENTS(videosink_pipelines),
	 (GSTPPipelineDescription *)(videosink_pipelines), 0,
	 GSTPROPS_KEY_DEFAULT_VIDEOSINK,
	 "videosink_optionmenu", "videosink_pipeline_entry",
	 "videosink_test_button",
	 NULL, NULL, NULL},
	/* videosrc pipelines */
	{
	 G_N_ELEMENTS(videosrc_pipelines),
	 (GSTPPipelineDescription *)(videosrc_pipelines), 0,
	 GSTPROPS_KEY_DEFAULT_VIDEOSRC,
	 "videosrc_optionmenu", "videosrc_pipeline_entry",
	 "videosrc_test_button",
	 NULL, NULL, NULL},
	/* audiosrc pipelines */
	{
	 G_N_ELEMENTS(audiosrc_pipelines),
	 (GSTPPipelineDescription *)(audiosrc_pipelines), 0,
	 GSTPROPS_KEY_DEFAULT_AUDIOSRC,
	 "audiosrc_optionmenu", "audiosrc_pipeline_entry",
	 "audiosrc_test_button",
	 NULL, NULL, NULL}
};

gint pipeline_editors_count = G_N_ELEMENTS(pipeline_editors);
