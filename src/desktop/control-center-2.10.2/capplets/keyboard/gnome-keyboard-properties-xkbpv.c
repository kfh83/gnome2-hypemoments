/* -*- mode: c; style: linux -*- */

/* gnome-keyboard-properties-xkbpv.c
 * Copyright (C) 2003 Sergey V. Oudaltsov
 *
 * Written by: Sergey V. Oudaltsov <svu@users.sourceforge.net>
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

#include <stdlib.h>
#include <string.h>

#include <gdk/gdkx.h>
#include <gnome.h>
#include <glade/glade.h>

#include "libgswitchit/gswitchit_config.h"
#include "libgswitchit/gswitchit_engine.h"

#include "capplet-util.h"

#include "gnome-keyboard-properties-xkb.h"
#include "libkbdraw/keyboard-drawing.h"

#ifdef HAVE_X11_EXTENSIONS_XKB_H
#include <X11/XKBlib.h>
#include <X11/extensions/XKBrules.h>

#define XKB_RULES_DIR "/usr/share/X11/xkb/rules"

static XkbRF_RulesPtr
load_xkb_rules (const char *rules_file)
{
  XkbRF_RulesPtr rules = NULL;
  char *path;

  if (rules_file != NULL && rules_file[0] != '\0')
    {
      if (rules_file[0] == '/')
        rules = XkbRF_Load ((char *) rules_file, NULL, True, True);
      else
        {
          path = g_build_filename (XKB_RULES_DIR, rules_file, NULL);
          rules = XkbRF_Load (path, NULL, True, True);
          g_free (path);
        }
    }
  if (rules == NULL)
    rules = XkbRF_Load (XKB_RULES_DIR "/evdev", NULL, True, True);
  if (rules == NULL)
    rules = XkbRF_Load (XKB_RULES_DIR "/base", NULL, True, True);
  return rules;
}

static gboolean
prepare_xkb_components (const XklConfigRec *data,
                        XkbComponentNamesRec *component_names)
{
  char *rules_file = NULL;
  XkbRF_VarDefsRec server_defs;
  XkbRF_VarDefsRec defs;
  XkbRF_RulesPtr rules;
  char *layouts = NULL;
  char *variants = NULL;
  char *options = NULL;
  gboolean ok = FALSE;

  memset (&server_defs, 0, sizeof (server_defs));
  memset (&defs, 0, sizeof (defs));
  memset (component_names, 0, sizeof (*component_names));

  XkbRF_GetNamesProp (GDK_DISPLAY (), &rules_file, &server_defs);
  rules = load_xkb_rules (rules_file);
  if (rules == NULL)
    goto out;

  defs.model = (data->model != NULL && data->model[0] != '\0')
    ? data->model
    : (server_defs.model != NULL ? server_defs.model : "pc105");
  if (data->layouts != NULL)
    layouts = g_strjoinv (",", data->layouts);
  if (data->variants != NULL)
    variants = g_strjoinv (",", data->variants);
  if (data->options != NULL)
    options = g_strjoinv (",", data->options);

  defs.layout = layouts;
  defs.variant = variants;
  defs.options = options;

  ok = XkbRF_GetComponents (rules, &defs, component_names) != False;
  XkbRF_Free (rules, True);

out:
  g_free (layouts);
  g_free (variants);
  g_free (options);
  free (rules_file);
  free (server_defs.model);
  free (server_defs.layout);
  free (server_defs.variant);
  free (server_defs.options);
  return ok;
}

static void
cleanup_xkb_components (XkbComponentNamesRec *component_names)
{
  free (component_names->keymap);
  free (component_names->keycodes);
  free (component_names->compat);
  free (component_names->types);
  free (component_names->symbols);
  free (component_names->geometry);
  memset (component_names, 0, sizeof (*component_names));
}
#endif

static KeyboardDrawingGroupLevel groupsLevels[] = {{0,0},{0,1},{0,2},{0,3}};
static KeyboardDrawingGroupLevel * pGroupsLevels[] = {
groupsLevels, groupsLevels+1, groupsLevels+2, groupsLevels+3 };

GtkWidget*
xkb_layout_preview_create_widget (GladeXML * chooserDialog)
{
  GtkWidget *kbdraw = keyboard_drawing_new ();
  
  keyboard_drawing_set_groups_levels (KEYBOARD_DRAWING (kbdraw), pGroupsLevels);
  return kbdraw;
}

void
xkb_layout_preview_update (GladeXML * chooserDialog)
{
#ifdef HAVE_X11_EXTENSIONS_XKB_H
  GtkWidget *chooser = CWID ("xkb_layout_chooser");
  GtkWidget *availableLayoutsTree = CWID ("xkb_layouts_available");
  GtkTreeSelection *selection =
    gtk_tree_view_get_selection (GTK_TREE_VIEW (availableLayoutsTree));
  GtkTreeIter selectedIter;
  GtkTreeModel *model;
  GtkWidget *kbdraw = GTK_WIDGET (g_object_get_data (G_OBJECT (chooser), "kbdraw"));
  if (kbdraw != NULL &&
      gtk_tree_selection_get_selected (selection, &model, &selectedIter))
    {
      gchar *id = NULL;
      XklConfigRec *data;
      XklEngine *engine = GSwitchItGetEngine ();
      char *layout = NULL, *variant = NULL;
      char *layouts[2] = { NULL, NULL };
      char *variants[2] = { NULL, NULL };
      XkbComponentNamesRec componentNames;

      gtk_tree_model_get (model, &selectedIter, AVAIL_LAYOUT_TREE_COL_ID, &id, -1);
      data = xkl_config_rec_new ();
      if (engine != NULL && xkl_config_rec_get_from_server (data, engine))
        {
          if (id != NULL && GSwitchItKbdConfigSplitItems (id, &layout, &variant)
              && variant != NULL)
            {
              layouts[0] = layout;
              variants[0] = variant;
            }
          else
            {
              layouts[0] = id;
              variants[0] = "";
            }
          xkl_config_rec_set_layouts (data, (const gchar **) layouts);
          xkl_config_rec_set_variants (data, (const gchar **) variants);

          if (prepare_xkb_components (data, &componentNames))
            {
              keyboard_drawing_set_keyboard (KEYBOARD_DRAWING (kbdraw), &componentNames);
              cleanup_xkb_components (&componentNames);
            }
        }
      g_object_unref (data);
      g_free (id);
    }
#endif
}
