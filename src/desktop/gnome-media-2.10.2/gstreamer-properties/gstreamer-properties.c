/* -*- mode: c; style: linux -*- */
/* -*- c-basic-offset: 2 -*- */

/* gstreamer-properties.c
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
#include <gconf/gconf-client.h>
#include <glade/glade.h>
#include <gtk/gtk.h>
#include <gst/gst.h>
#include "gstreamer-properties-structs.h"
#include "pipeline-tests.h"

#define WID(s) glade_xml_get_widget (interface_xml, s)
#define GSTP_GCONF_PREFIX "/system/gstreamer/1.0/"

static GladeXML *interface_xml;
static GtkDialog *main_window;

static gchar pipeline_editor_property[] = "gstp-editor";
static gchar pipeline_desc_property[] = "gstp-pipe-desc";

gchar *
gstp_gconf_get_string (const gchar *key)
{
	GConfClient *client;
	gchar *full_key;
	gchar *val;

	client = gconf_client_get_default ();
	full_key = g_strconcat (GSTP_GCONF_PREFIX, key, NULL);
	val = gconf_client_get_string (client, full_key, NULL);
	g_free (full_key);
	g_object_unref (client);
	return val;
}

void
gstp_gconf_set_string (const gchar *key, const gchar *value)
{
	GConfClient *client;
	gchar *full_key;

	if (value == NULL)
		return;

	client = gconf_client_get_default ();
	full_key = g_strconcat (GSTP_GCONF_PREFIX, key, NULL);
	gconf_client_set_string (client, full_key, value, NULL);
	g_free (full_key);
	g_object_unref (client);
}

static gboolean
pipeline_is_available (const gchar *pipeline_str)
{
	gchar **parts;
	gboolean ok = TRUE;
	gint i;

	if (pipeline_str == NULL || *pipeline_str == '\0')
		return TRUE;

	parts = g_strsplit (pipeline_str, "!", -1);
	for (i = 0; parts[i] != NULL; i++) {
		gchar *trimmed = g_strstrip (parts[i]);
		gchar *space;
		gchar *factory_name;
		GstElementFactory *factory;

		if (*trimmed == '\0')
			continue;

		space = strpbrk (trimmed, " \t\n\r");
		if (space != NULL)
			factory_name = g_strndup (trimmed, (gsize) (space - trimmed));
		else
			factory_name = g_strdup (trimmed);

		factory = gst_element_factory_find (factory_name);
		g_free (factory_name);

		if (factory == NULL) {
			ok = FALSE;
			break;
		}
		gst_object_unref (factory);
	}
	g_strfreev (parts);

	return ok;
}

static void
dialog_response (GtkDialog *widget, gint response_id, GladeXML *dialog)
{
	if (response_id == GTK_RESPONSE_HELP)
		gnome_help_display ("gstreamer-properties.xml", NULL, NULL);
	else
		gtk_main_quit ();
}

static void
test_button_clicked (GtkButton *button, gpointer user_data)
{
	GSTPPipelineEditor *editor = (GSTPPipelineEditor *) user_data;
	GSTPPipelineDescription *pipeline_desc = editor->pipeline_desc + editor->cur_pipeline_index;

	if (pipeline_desc->is_custom) {
		GtkEntry *entry = editor->entry;
		pipeline_desc->pipeline = g_strdup (gtk_entry_get_text (GTK_ENTRY (entry)));
	}

	user_test_pipeline (interface_xml, GTK_WINDOW (main_window), pipeline_desc);

	if (pipeline_desc->is_custom) {
		g_free (pipeline_desc->pipeline);
		pipeline_desc->pipeline = NULL;
	}
}

static void
update_from_option (GSTPPipelineEditor *editor,
		    GSTPPipelineDescription *pipeline_desc)
{
	if (editor == NULL || pipeline_desc == NULL)
		return;

	editor->cur_pipeline_index = pipeline_desc->index;

	if (pipeline_desc->is_custom == FALSE) {
		if (pipeline_desc->pipeline)
			gtk_entry_set_text (editor->entry, pipeline_desc->pipeline);
		gtk_widget_set_sensitive (GTK_WIDGET (editor->entry), FALSE);

		/* Update GConf */
		gstp_gconf_set_string (editor->gconf_key, pipeline_desc->pipeline);
	} else {
		gtk_widget_set_sensitive (GTK_WIDGET (editor->entry), TRUE);
	}
}

static void
set_menuitem_by_pipeline (GtkWidget *widget, gpointer data)
{
	GSTPPipelineEditor *editor = (GSTPPipelineEditor *) data;
	if (GTK_IS_MENU_ITEM (widget)) {
		GtkMenuItem *mi = GTK_MENU_ITEM (widget);
		GSTPPipelineDescription *pipeline_desc =
			(GSTPPipelineDescription *) g_object_get_data (G_OBJECT (mi), pipeline_desc_property);
		if (pipeline_desc == (editor->pipeline_desc + editor->cur_pipeline_index)) {
			GtkMenuShell *menu = GTK_MENU_SHELL (gtk_option_menu_get_menu (editor->optionmenu));
			gint idx = g_list_index (menu->children, mi);
			if (idx >= 0)
				gtk_option_menu_set_history (editor->optionmenu, (guint) idx);
		}
	}
}

static void
update_from_gconf (GSTPPipelineEditor *editor,
		   const gchar *pipeline_str)
{
	/* Iterate over the pipelines in the editor, and locate the one
	   matching this pipeline_str. If none, then use 'Custom' entry */
	gint i = 0;
	gint custom_desc = -1;

	editor->cur_pipeline_index = -1;
	for (i = 0; i < editor->n_pipeline_desc; i++) {
		GSTPPipelineDescription *pipeline_desc = editor->pipeline_desc + i;

		if (pipeline_desc->is_custom == TRUE) {
			custom_desc = i;
		} else if (pipeline_desc->valid_pipeline &&
			   pipeline_str != NULL &&
			   pipeline_desc->pipeline != NULL &&
			   !strcmp (pipeline_desc->pipeline, pipeline_str)) {
			editor->cur_pipeline_index = i;
			break;
		}
	}

	if (editor->cur_pipeline_index < 0) {
		editor->cur_pipeline_index = custom_desc;
		if (custom_desc >= 0) {
			gtk_entry_set_text (editor->entry, pipeline_str ? pipeline_str : "");
			if (pipeline_str == NULL || *pipeline_str == '\0')
				gtk_widget_set_sensitive (GTK_WIDGET (editor->test_button), FALSE);
		}
	}

	if (editor->cur_pipeline_index >= 0) {
		GtkMenu *menu = GTK_MENU (gtk_option_menu_get_menu (editor->optionmenu));
		gtk_container_foreach (GTK_CONTAINER (menu), set_menuitem_by_pipeline, editor);
		update_from_option (editor, editor->pipeline_desc + editor->cur_pipeline_index);
	}
}

static void
pipeline_option_changed (GtkOptionMenu *optionmenu, gpointer user_data)
{
	GSTPPipelineEditor *editor = (GSTPPipelineEditor *) user_data;
	GtkMenu *menu = NULL;
	GtkMenuItem *mi = NULL;
	GSTPPipelineDescription *pipeline_desc = NULL;

	menu = GTK_MENU (gtk_option_menu_get_menu (optionmenu));
	if (menu == NULL)
		return;
	mi = GTK_MENU_ITEM (gtk_menu_get_active (menu));
	if (mi == NULL)
		return;
	pipeline_desc =
		(GSTPPipelineDescription *) g_object_get_data (G_OBJECT (mi), pipeline_desc_property);

	update_from_option (editor, pipeline_desc);
}

static void
entry_changed (GtkEditable *editable, gpointer user_data)
{
	GSTPPipelineEditor *editor = (GSTPPipelineEditor *) user_data;
	const gchar *new_text = gtk_entry_get_text (GTK_ENTRY (editable));

	if (new_text == NULL || *new_text == '\0') {
		gtk_widget_set_sensitive (GTK_WIDGET (editor->test_button), FALSE);
	} else {
		gtk_widget_set_sensitive (GTK_WIDGET (editor->test_button), TRUE);
	}
	/* Update GConf */
	gstp_gconf_set_string (editor->gconf_key, new_text);
}

static GtkOptionMenu *
create_pipeline_menu (GladeXML *dialog, GSTPPipelineEditor *editor)
{
	GtkOptionMenu *option = NULL;
	gint i;
	GSTPPipelineDescription *pipeline_desc = editor->pipeline_desc;

	option = GTK_OPTION_MENU (WID (editor->optionmenu_name));
	if (option) {
		GtkMenu *menu = GTK_MENU (gtk_menu_new ());
		GtkMenuItem *mi = NULL;

		for (i = 0; i < editor->n_pipeline_desc; i++) {
			GSTPPipelineDescription *cur_pipeline_desc = &(pipeline_desc[i]);

			if (cur_pipeline_desc->pipeline != NULL) {
				if (!pipeline_is_available (cur_pipeline_desc->pipeline)) {
					cur_pipeline_desc->valid_pipeline = FALSE;
					continue;
				}
				cur_pipeline_desc->valid_pipeline = TRUE;
			} else {
				cur_pipeline_desc->valid_pipeline = TRUE;
			}

			mi = GTK_MENU_ITEM (gtk_menu_item_new_with_label (_(cur_pipeline_desc->name)));
			cur_pipeline_desc->index = i;
			g_object_set_data (G_OBJECT (mi), pipeline_desc_property,
					   (gpointer) cur_pipeline_desc);
			gtk_widget_show (GTK_WIDGET (mi));
			gtk_menu_shell_append (GTK_MENU_SHELL (menu), GTK_WIDGET (mi));
		}

		gtk_option_menu_set_menu (option, GTK_WIDGET (menu));
	}

	return option;
}

static void
init_pipeline_editor (GladeXML *dialog, GSTPPipelineEditor *editor)
{
	gchar *gconf_init_pipe = NULL;

	editor->optionmenu = create_pipeline_menu (dialog, editor);
	editor->entry = GTK_ENTRY (WID (editor->entry_name));
	editor->test_button = GTK_BUTTON (WID (editor->test_button_name));

	if (!(editor->entry && editor->optionmenu && editor->test_button))
		return;

	g_object_set_data (G_OBJECT (editor->optionmenu), pipeline_editor_property, (gpointer) editor);
	g_signal_connect (G_OBJECT (editor->optionmenu), "changed", G_CALLBACK (pipeline_option_changed), (gpointer) editor);
	g_object_set_data (G_OBJECT (editor->entry), pipeline_editor_property, (gpointer) editor);
	g_signal_connect (G_OBJECT (editor->entry), "changed", G_CALLBACK (entry_changed), (gpointer) editor);
	g_object_set_data (G_OBJECT (editor->test_button), pipeline_editor_property, (gpointer) editor);
	g_signal_connect (G_OBJECT (editor->test_button), "clicked", G_CALLBACK (test_button_clicked), (gpointer) editor);

	gconf_init_pipe = gstp_gconf_get_string (editor->gconf_key);

	if (gconf_init_pipe != NULL && *gconf_init_pipe != '\0') {
		update_from_gconf (editor, gconf_init_pipe);
	} else {
		gint i;
		for (i = 0; i < editor->n_pipeline_desc; i++) {
			if (editor->pipeline_desc[i].valid_pipeline &&
			    !editor->pipeline_desc[i].is_custom) {
				update_from_gconf (editor, editor->pipeline_desc[i].pipeline);
				break;
			}
		}
	}
	g_free (gconf_init_pipe);
}

static void
create_dialog (void)
{
	gint i = 0;
	GdkPixbuf *icon = NULL;

	for (i = 0; i < pipeline_editors_count; i++) {
		init_pipeline_editor (interface_xml, pipeline_editors + i);
	}

	main_window = GTK_DIALOG (WID ("gst_properties_dialog"));
	if (!main_window) {
		/* Fatal error */
		gnome_app_error (GNOME_APP (gnome_program_get ()), _("Failure instantiating main window"));
		return;
	}

	g_signal_connect (G_OBJECT (main_window),
			  "response", G_CALLBACK (dialog_response), interface_xml);
	icon = gdk_pixbuf_new_from_file (GSTPROPS_ICONDIR "/gstreamer-properties.png", NULL);
	if (icon) {
		gtk_window_set_icon (GTK_WINDOW (main_window), icon);
		g_object_unref (icon);
	} else {
		g_print ("Error loading main window icon %s\n", GSTPROPS_ICONDIR "/gstreamer-properties.png");
	}
	gtk_widget_show (GTK_WIDGET (main_window));
}

int
main (int argc, char **argv)
{
	bindtextdomain (GETTEXT_PACKAGE, GNOMELOCALEDIR);
	bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
	textdomain (GETTEXT_PACKAGE);

	gnome_program_init ("gstreamer-properties", VERSION, LIBGNOMEUI_MODULE,
			    argc, argv, GNOME_PARAM_APP_DATADIR, DATADIR, NULL);
	gst_init (&argc, &argv);

	if (g_file_test ("gstreamer-properties.glade", G_FILE_TEST_EXISTS) == TRUE) {
		interface_xml = glade_xml_new ("gstreamer-properties.glade", NULL, NULL);
	} else if (g_file_test (GSTPROPS_GLADEDIR "/gstreamer-properties.glade", G_FILE_TEST_EXISTS) == TRUE) {
		interface_xml = glade_xml_new (GSTPROPS_GLADEDIR "/gstreamer-properties.glade", NULL, NULL);
	}

	if (!interface_xml) {
		/* Fatal error */
		char *err = g_strdup_printf (_("Could not load UI resource %s"), "gstreamer-properties.glade");
		g_print ("Error: could not load glade file gstreamer-properties.glade\n");
		gnome_app_error (GNOME_APP (gnome_program_get ()), err);
		g_free (err);
		return 1;
	}

	create_dialog ();
	if (main_window)
		gtk_main ();

	return 0;
}
