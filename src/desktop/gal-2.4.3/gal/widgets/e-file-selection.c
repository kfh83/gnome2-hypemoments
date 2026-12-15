/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/* 
 * e-file-selection.c
 * Copyright 2000, 2001, Ximian, Inc.
 *
 * Authors:
 *   Chris Lahey <clahey@ximian.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License, version 2, as published by the Free Software Foundation.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA
 * 02111-1307, USA.
 */

#include <gtk/gtksignal.h>
#include <gtk/gtkentry.h>
#include <gtk/gtkbox.h>
#include <gtk/gtktreeview.h>
#include <gtk/gtktreeselection.h>
#include <gdk/gdkkeysyms.h>
#include "e-file-selection.h"
#include "gal/util/e-util.h"
#include "gal/util/e-i18n.h"
#include <string.h>

#define PARENT_TYPE (gtk_file_selection_get_type ())
static GtkFileSelectionClass *parent_class = NULL;

enum {
	PROP_0,
	PROP_MULTIPLE
};

struct _EFileSelectionPrivate {
	guint multiple : 1;
	guint in_selection_changed : 1;
	guint in_entry_changed : 1;
	GtkWidget *selection_entry;
};

static void
efs_get_property (GObject *object,
		  guint prop_id,
		  GValue *value,
		  GParamSpec *pspec)
{
	EFileSelection *selection = E_FILE_SELECTION (object);

	switch (prop_id){
	case PROP_MULTIPLE:
		g_value_set_boolean (value, selection->priv->multiple);
		break;
	default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
		break;
	}
}

static void
efs_set_property (GObject *object,
		  guint prop_id,
		  const GValue *value,
		  GParamSpec *pspec)
{
	EFileSelection *selection = E_FILE_SELECTION (object);

	switch (prop_id){
	case PROP_MULTIPLE:
		selection->priv->multiple = g_value_get_boolean (value);
		gtk_file_selection_set_select_multiple (GTK_FILE_SELECTION (selection),
							selection->priv->multiple);
		break;
	default:
		break;
	}
}

static void
efs_finalize (GObject *object)
{
	EFileSelection *selection = E_FILE_SELECTION (object);

	g_free (selection->priv);
	selection->priv = NULL;

	if (G_OBJECT_CLASS (parent_class)->finalize)
		G_OBJECT_CLASS (parent_class)->finalize (object);
}

static void
e_file_selection_class_init (EFileSelectionClass *klass)
{
	GObjectClass *object_class;

	object_class     = (GObjectClass*) klass;

	object_class->get_property = efs_get_property;
	object_class->set_property = efs_set_property;
	object_class->finalize     = efs_finalize;

	parent_class = g_type_class_ref (PARENT_TYPE);

	g_object_class_install_property (object_class, PROP_MULTIPLE,
					 g_param_spec_boolean ("multiple",
							       _( "Multiple" ),
							       _( "Multiple" ),
							       FALSE,
							       G_PARAM_READWRITE));
}

static gint
e_file_selection_entry_key_press (GtkWidget   *widget,
				  GdkEventKey *event,
				  gpointer     user_data)
{
	EFileSelection *efs;
	char *text;

	g_return_val_if_fail (widget != NULL, FALSE);
	g_return_val_if_fail (event != NULL, FALSE);

	if (event->keyval == GDK_Tab) {
		int selection_index;
		efs = E_FILE_SELECTION (user_data);
		text = (char *) gtk_entry_get_text (GTK_ENTRY (efs->priv->selection_entry));

		text = g_strdup (text);

		gtk_file_selection_complete (GTK_FILE_SELECTION (efs), text);

		g_free (text);

		text = (char *) gtk_entry_get_text (GTK_ENTRY (GTK_FILE_SELECTION (efs)->selection_entry));
		gtk_entry_set_text (GTK_ENTRY (efs->priv->selection_entry), text);

		selection_index = gtk_editable_get_position (GTK_EDITABLE (GTK_FILE_SELECTION (efs)->selection_entry));
		gtk_editable_set_position (GTK_EDITABLE (efs->priv->selection_entry), selection_index);

		g_signal_stop_emission_by_name (widget, "key_press_event");

		return TRUE;
	}

	return FALSE;
}

static void
e_file_selection_entry_changed (GtkWidget   *widget,
				EFileSelection *efs)
{
	GtkTreeSelection *sel;

	if (efs->priv->in_entry_changed || efs->priv->in_selection_changed)
		return;

	efs->priv->in_entry_changed = TRUE;

	sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (GTK_FILE_SELECTION (efs)->file_list));
	gtk_tree_selection_unselect_all (sel);

	efs->priv->in_entry_changed = FALSE;
}

static void
selection_changed (EFileSelection *efs)
{
	GtkTreeSelection *sel;
	GtkTreeModel *model = NULL;
	GList *rows;

	if (efs->priv->in_entry_changed || efs->priv->in_selection_changed)
		return;

	efs->priv->in_selection_changed = TRUE;

	sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (GTK_FILE_SELECTION (efs)->file_list));
	rows = gtk_tree_selection_get_selected_rows (sel, &model);

	if (rows && model) {
		int count = g_list_length (rows);
		char **strings = g_new0 (char *, count + 1);
		GList *node;
		int i = 0;
		char *text;

		for (node = rows; node; node = node->next) {
			GtkTreeIter iter;
			if (gtk_tree_model_get_iter (model, &iter, node->data))
				gtk_tree_model_get (model, &iter, 0, &strings[i++], -1);
		}
		strings[i] = NULL;

		text = g_strjoinv (", ", strings);
		gtk_entry_set_text (GTK_ENTRY (efs->priv->selection_entry), text);
		g_free (text);
		g_strfreev (strings);
	} else {
		const char *text = gtk_entry_get_text (GTK_ENTRY (GTK_FILE_SELECTION (efs)->selection_entry));
		gtk_entry_set_text (GTK_ENTRY (efs->priv->selection_entry), text);
	}

	{
		GList *l;
		for (l = rows; l; l = l->next)
			gtk_tree_path_free (l->data);
		g_list_free (rows);
	}

	efs->priv->in_selection_changed = FALSE;
}

static void
tree_selection_changed (GtkTreeSelection *selection, EFileSelection *efs)
{
	selection_changed (efs);
}

static gboolean
entry_focus_in (GtkWidget *widget, GdkEventFocus *event, GtkWidget *ok_button)
{
	gtk_widget_grab_default (ok_button);
	return FALSE;
}

static void
e_file_selection_init (EFileSelection *file_selection)
{
	GtkWidget *widget;
	GtkWidget *parent;
	GtkWidget *entry;
	GtkTreeSelection *sel;

	file_selection->priv = g_new (EFileSelectionPrivate, 1);

	file_selection->priv->multiple = FALSE;
	file_selection->priv->in_selection_changed = FALSE;
	file_selection->priv->in_entry_changed = FALSE;
	file_selection->priv->selection_entry = entry = gtk_entry_new();

	g_signal_connect (entry, "key_press_event",
			  G_CALLBACK (e_file_selection_entry_key_press), file_selection);
	g_signal_connect (entry, "changed",
			  G_CALLBACK (e_file_selection_entry_changed), file_selection);
	g_signal_connect (entry, "focus_in_event",
			  G_CALLBACK (entry_focus_in),
			  GTK_FILE_SELECTION (file_selection)->ok_button);
	g_signal_connect_swapped (entry, "activate",
				  G_CALLBACK (gtk_button_clicked),
				  GTK_FILE_SELECTION (file_selection)->ok_button);

	widget = GTK_FILE_SELECTION (file_selection)->selection_entry;
	parent = widget->parent;

	if (!parent)
		return;

	gtk_widget_hide (widget);
	gtk_box_pack_start (GTK_BOX (parent), file_selection->priv->selection_entry, TRUE, TRUE, 0);
	gtk_widget_show (file_selection->priv->selection_entry);

	sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (GTK_FILE_SELECTION (file_selection)->file_list));
	g_signal_connect (sel, "changed",
			  G_CALLBACK (tree_selection_changed), file_selection);
}

E_MAKE_TYPE (e_file_selection,
	     "EFileSelection",
	     EFileSelection,
	     e_file_selection_class_init,
	     e_file_selection_init,
	     PARENT_TYPE)

GtkWidget *
e_file_selection_new (char *title)
{
	EFileSelection *selection = g_object_new (E_FILE_SELECTION_TYPE, NULL);
	gtk_window_set_title (GTK_WINDOW (selection), title);
	return GTK_WIDGET (selection);
}

char **
e_file_selection_get_filenames (EFileSelection *efs)
{
	GtkTreeSelection *sel;
	GtkTreeModel *model = NULL;
	GList *rows;
	char **ret_val;

	sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (GTK_FILE_SELECTION (efs)->file_list));
	rows = gtk_tree_selection_get_selected_rows (sel, &model);

	if (rows && model) {
		char *filesel_path, *slash;
		GList *node;
		int count = g_list_length (rows);
		int i = 0;

		filesel_path = g_strdup (gtk_file_selection_get_filename (GTK_FILE_SELECTION (efs)));
		slash = strrchr (filesel_path, '/');
		if (slash)
			slash[1] = '\0';

		ret_val = g_new0 (char *, count + 1);
		for (node = rows; node; node = node->next) {
			GtkTreeIter iter;
			if (gtk_tree_model_get_iter (model, &iter, node->data)) {
				char *text = NULL;
				gtk_tree_model_get (model, &iter, 0, &text, -1);
				if (text) {
					ret_val[i++] = (filesel_path && *text != '/')
						? g_strconcat (filesel_path, text, NULL)
						: g_strdup (text);
					g_free (text);
				}
			}
		}
		ret_val[i] = NULL;
		g_free (filesel_path);
	} else {
		const char *text;
		char *filesel_path, *slash;

		filesel_path = g_strdup (gtk_file_selection_get_filename (GTK_FILE_SELECTION (efs)));
		slash = strrchr (filesel_path, '/');
		if (slash)
			slash[1] = '\0';

		text = gtk_entry_get_text (GTK_ENTRY (efs->priv->selection_entry));

		ret_val = g_new (char *, 2);
		ret_val[0] = (filesel_path && *text != '/') ? g_strconcat (filesel_path, text, NULL) : g_strdup (text);
		ret_val[1] = NULL;

		g_free (filesel_path);
	}

	{
		GList *l;
		for (l = rows; l; l = l->next)
			gtk_tree_path_free (l->data);
		g_list_free (rows);
	}

	return ret_val;
}
