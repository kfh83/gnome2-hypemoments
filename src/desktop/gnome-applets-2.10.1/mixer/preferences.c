/* GNOME Volume Applet
 * Copyright (C) 2004 Ronald Bultje <rbultje@ronald.bitfreak.net>
 *
 * preferences.c: preferences screen
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <string.h>

#include <glib/gi18n.h>

#include <gtk/gtkbox.h>
#include <gtk/gtkcellrenderertext.h>
#include <gtk/gtkcombobox.h>
#include <gtk/gtkdialog.h>
#include <gtk/gtklabel.h>
#include <gtk/gtkliststore.h>
#include <gtk/gtkmisc.h>
#include <gtk/gtkscrolledwindow.h>
#include <gtk/gtkstock.h>
#include <gtk/gtktreemodel.h>
#include <gtk/gtktreeselection.h>
#include <gtk/gtkvbox.h>

#include "preferences.h"
#include "keys.h"

enum {
  COL_LABEL,
  COL_NAME,
  NUM_COLS
};

static void	gnome_volume_applet_preferences_class_init	(GnomeVolumeAppletPreferencesClass *klass);
static void	gnome_volume_applet_preferences_init	(GnomeVolumeAppletPreferences *prefs);
static void	gnome_volume_applet_preferences_dispose (GObject *object);
static void	gnome_volume_applet_preferences_response (GtkDialog *dialog,
							  gint       response_id);

static void	cb_dev_selected				(GtkComboBox *box,
							 gpointer    data);

static void	cb_track_selected			(GtkTreeSelection *selection,
							 gpointer          data);

static void	cb_mixer				(GvaMixer *mixer,
							 gpointer  data);


G_DEFINE_TYPE (GnomeVolumeAppletPreferences, gnome_volume_applet_preferences, GTK_TYPE_DIALOG)

static void
gnome_volume_applet_preferences_class_init (GnomeVolumeAppletPreferencesClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  GtkDialogClass *gtkdialog_class = (GtkDialogClass *) klass;

  gobject_class->dispose = gnome_volume_applet_preferences_dispose;
  gtkdialog_class->response = gnome_volume_applet_preferences_response;
}

static void
gnome_volume_applet_preferences_init (GnomeVolumeAppletPreferences *prefs)
{
  GtkWidget *box, *label, *view;
  GtkListStore *store;
  GtkTreeSelection *sel;
  GtkTreeViewColumn *col;
  GtkCellRenderer *render;

  prefs->applet = NULL;
  prefs->mixer = NULL;
  prefs->kind = MIXER_PLAYBACK;
  prefs->track = NULL;
  prefs->lock = FALSE;

  /* make window look cute */
  gtk_window_set_title (GTK_WINDOW (prefs), _("Volume Control Preferences"));
  gtk_dialog_set_has_separator (GTK_DIALOG (prefs), FALSE);
  gtk_container_set_border_width (GTK_CONTAINER (prefs), 5);
  gtk_box_set_spacing (GTK_BOX (GTK_DIALOG(prefs)->vbox), 2);
  gtk_dialog_add_buttons (GTK_DIALOG (prefs),
			  GTK_STOCK_CLOSE, GTK_RESPONSE_CLOSE,
			  /* help goes here (future) */
			  NULL);

  /* add a treeview for all the properties */
  box = gtk_vbox_new (FALSE, 6);
  gtk_container_set_border_width (GTK_CONTAINER (box), 5);

  label = gtk_label_new (_("[!] Select the device to control."));
  gtk_misc_set_alignment (GTK_MISC (label), 0.0, 0.5);
  gtk_box_pack_start (GTK_BOX (box), label, FALSE, FALSE, 0);
  gtk_widget_show (label);

  /* optionmenu */
  prefs->optionmenu = gtk_combo_box_new_text ();
  gtk_box_pack_start (GTK_BOX (box), prefs->optionmenu, FALSE, FALSE, 0);
  gtk_widget_show (prefs->optionmenu);
  /* in the order of MixerKind */
  gtk_combo_box_append_text (GTK_COMBO_BOX (prefs->optionmenu), _("[!] Playback"));
  gtk_combo_box_append_text (GTK_COMBO_BOX (prefs->optionmenu), _("[!] Recording"));
  g_signal_connect (prefs->optionmenu, "changed",
		    G_CALLBACK (cb_dev_selected), prefs);

  store = gtk_list_store_new (NUM_COLS,
			      G_TYPE_STRING, G_TYPE_STRING);
  prefs->treeview = gtk_tree_view_new_with_model (GTK_TREE_MODEL (store));
  g_object_unref (store);
  gtk_tree_view_set_headers_visible (GTK_TREE_VIEW (prefs->treeview), FALSE);

  /* viewport for lots of tracks */
  view = gtk_scrolled_window_new (NULL, NULL);
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (view),
				  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (view),
				       GTK_SHADOW_IN);
  gtk_widget_set_size_request (view, -1, 100);

  gtk_container_add (GTK_CONTAINER (view), prefs->treeview);
  gtk_box_pack_start (GTK_BOX (box), view, TRUE, TRUE, 0);

  gtk_widget_show (prefs->treeview);
  gtk_widget_show (view);

  /* treeview internals */
  sel = gtk_tree_view_get_selection (GTK_TREE_VIEW (prefs->treeview));
  gtk_tree_selection_set_mode (sel, GTK_SELECTION_SINGLE);
  g_signal_connect (sel, "changed", G_CALLBACK (cb_track_selected), prefs);

  render = gtk_cell_renderer_text_new ();
  col = gtk_tree_view_column_new_with_attributes ("Track name", render,
						  "text", COL_LABEL,
						  NULL);
  gtk_tree_view_column_set_clickable (col, TRUE);
  gtk_tree_view_append_column (GTK_TREE_VIEW (prefs->treeview), col);
  gtk_tree_view_set_search_column (GTK_TREE_VIEW (prefs->treeview), COL_LABEL);

  /* and show */
  gtk_box_pack_start (GTK_BOX (GTK_DIALOG (prefs)->vbox), box,
		      TRUE, TRUE, 0);
  gtk_widget_show (box);
}

GtkWidget *
gnome_volume_applet_preferences_new (PanelApplet *applet,
				     GvaMixer    *mixer,
				     MixerKind    kind,
				     const gchar *track)
{
  GnomeVolumeAppletPreferences *prefs;

  /* element */
  prefs = g_object_new (GNOME_VOLUME_APPLET_TYPE_PREFERENCES, NULL);
  prefs->applet = g_object_ref (applet);

  prefs->mixer = g_object_ref (mixer);
  g_signal_connect (mixer, "changed", G_CALLBACK (cb_mixer), prefs);

  gnome_volume_applet_preferences_change (prefs, kind, track);

  return GTK_WIDGET (prefs);
}

static void
gnome_volume_applet_preferences_dispose (GObject *object)
{
  GnomeVolumeAppletPreferences *prefs = GNOME_VOLUME_APPLET_PREFERENCES (object);

  if (prefs->applet) {
    g_object_unref (G_OBJECT (prefs->applet));
    prefs->applet = NULL;
  }

  if (prefs->mixer) {
    g_signal_handlers_disconnect_by_data (prefs->mixer, prefs);
    g_clear_object (&prefs->mixer);
  }

  g_clear_pointer (&prefs->track, g_free);

  G_OBJECT_CLASS (gnome_volume_applet_preferences_parent_class)->dispose (object);
}

static void
gnome_volume_applet_preferences_response (GtkDialog *dialog,
					  gint       response_id)
{
  switch (response_id) {
    case GTK_RESPONSE_CLOSE:
      gtk_widget_destroy (GTK_WIDGET (dialog));
      break;

    default:
      break;
  }

  if (((GtkDialogClass *) gnome_volume_applet_preferences_parent_class)->response)
    ((GtkDialogClass *) gnome_volume_applet_preferences_parent_class)->response (dialog, response_id);
}

/*
 * Show the devices of the current kind.
 */

static gboolean
shows_devices (GtkTreeModel *model,
	       const GList  *devices)
{
  GtkTreeIter iter;
  gboolean more;

  /* the first row is the default device */
  if (!gtk_tree_model_get_iter_first (model, &iter))
    return FALSE;

  for (more = gtk_tree_model_iter_next (model, &iter); more && devices;
       more = gtk_tree_model_iter_next (model, &iter), devices = devices->next) {
    const MixerDevice *device = devices->data;
    g_autofree gchar *label = NULL, *name = NULL;

    gtk_tree_model_get (model, &iter, COL_LABEL, &label, COL_NAME, &name, -1);
    if (g_strcmp0 (label, device->label) || g_strcmp0 (name, device->name))
      return FALSE;
  }

  return !more && !devices;
}

static void
show_devices (GnomeVolumeAppletPreferences *prefs)
{
  GtkTreeView *view = GTK_TREE_VIEW (prefs->treeview);
  GtkTreeModel *model = gtk_tree_view_get_model (view);
  GtkListStore *store = GTK_LIST_STORE (model);
  GtkTreeSelection *sel = gtk_tree_view_get_selection (view);
  const GList *item = gva_mixer_get_devices (prefs->mixer, prefs->kind);
  GtkTreeIter iter;
  gboolean more;

  prefs->lock = TRUE;

  if (!shows_devices (model, item)) {
    gtk_list_store_clear (store);
    gtk_list_store_insert_with_values (store, NULL, -1,
				       COL_LABEL, _("[!] Default"),
				       COL_NAME, "",
				       -1);
    for (; item != NULL; item = item->next) {
      const MixerDevice *device = item->data;

      gtk_list_store_insert_with_values (store, NULL, -1,
					 COL_LABEL, device->label,
					 COL_NAME, device->name,
					 -1);
    }
  }

  /* without the device of the settings, the applet uses the default one */
  gtk_tree_model_get_iter_first (model, &iter);
  gtk_tree_selection_select_iter (sel, &iter);
  for (more = TRUE; more; more = gtk_tree_model_iter_next (model, &iter)) {
    g_autofree gchar *name = NULL;

    gtk_tree_model_get (model, &iter, COL_NAME, &name, -1);
    if (!g_strcmp0 (name, prefs->track)) {
      gtk_tree_selection_select_iter (sel, &iter);
      break;
    }
  }

  prefs->lock = FALSE;
}

void
gnome_volume_applet_preferences_change (GnomeVolumeAppletPreferences *prefs,
					MixerKind    kind,
					const gchar *track)
{
  prefs->kind = kind;
  g_free (prefs->track);
  prefs->track = g_strdup (track);

  prefs->lock = TRUE;
  gtk_combo_box_set_active (GTK_COMBO_BOX (prefs->optionmenu), kind);
  show_devices (prefs);
}

static void
cb_mixer (GvaMixer *mixer,
	  gpointer  data)
{
  show_devices (data);
}

/*
 * Select callback (menu/tree).
 */

static void
cb_dev_selected (GtkComboBox *box,
		 gpointer    data)
{
  GnomeVolumeAppletPreferences *prefs = data;

  if (prefs->lock)
    return;

  /* The devices of the other kind have other names. */
  panel_applet_gconf_set_string (prefs->applet,
				 GNOME_VOLUME_APPLET_KEY_ACTIVE_TRACK, "", NULL);
  panel_applet_gconf_set_string (prefs->applet,
				 GNOME_VOLUME_APPLET_KEY_ACTIVE_ELEMENT,
				 gtk_combo_box_get_active (box) == MIXER_RECORDING ?
				 GNOME_VOLUME_APPLET_ELEMENT_RECORDING :
				 GNOME_VOLUME_APPLET_ELEMENT_PLAYBACK, NULL);
}

static void
cb_track_selected (GtkTreeSelection *selection,
		   gpointer          data)
{
  GnomeVolumeAppletPreferences *prefs = data;
  g_autofree gchar *name = NULL;
  GtkTreeModel *model;
  GtkTreeIter iter;

  if (prefs->lock || !gtk_tree_selection_get_selected (selection, &model, &iter))
    return;

  gtk_tree_model_get (model, &iter, COL_NAME, &name, -1);
  panel_applet_gconf_set_string (prefs->applet,
				 GNOME_VOLUME_APPLET_KEY_ACTIVE_TRACK, name, NULL);
}
