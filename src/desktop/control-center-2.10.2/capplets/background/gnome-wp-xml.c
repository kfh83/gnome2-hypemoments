/*
 *  Authors: Rodney Dawes <dobey@ximian.com>
 *
 *  Copyright 2003-2005 Novell, Inc. (www.novell.com)
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of version 2 of the GNU General Public License
 *  as published by the Free Software Foundation
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Street #330, Boston, MA 02111-1307, USA.
 *
 */

#include <math.h>
#include "gnome-wp-capplet.h"

static gchar *
gnome_wp_xml_resolve_background_xml (const gchar *xml_filename)
{
  xmlDoc *doc;
  xmlNode *root, *node, *child, *size_node;
  gchar *best_path = NULL;
  gdouble screen_ratio = 16.0 / 9.0;
  gint screen_w = 1920, screen_h = 1080;
  gdouble best_score = G_MAXDOUBLE;

  if (gdk_screen_get_default () != NULL) {
    GdkScreen *screen = gdk_screen_get_default ();
    GdkRectangle monitor;
    gdk_screen_get_monitor_geometry (screen, gdk_screen_get_primary_monitor (screen), &monitor);
    screen_w = monitor.width;
    screen_h = monitor.height;
    if (screen_h > 0)
      screen_ratio = (gdouble) screen_w / (gdouble) screen_h;
  }

  doc = xmlParseFile (xml_filename);
  if (doc == NULL)
    return NULL;

  root = xmlDocGetRootElement (doc);
  if (root == NULL || strcmp ((const char *) root->name, "background") != 0) {
    xmlFreeDoc (doc);
    return NULL;
  }

  for (node = root->children; node != NULL; node = node->next) {
    if (node->type != XML_ELEMENT_NODE ||
	strcmp ((const char *) node->name, "static") != 0)
      continue;

    for (child = node->children; child != NULL; child = child->next) {
      if (child->type != XML_ELEMENT_NODE ||
	  strcmp ((const char *) child->name, "file") != 0)
	continue;

      /* Check for <size width="..." height="...">path</size> children */
      for (size_node = child->children; size_node != NULL; size_node = size_node->next) {
	if (size_node->type != XML_ELEMENT_NODE ||
	    strcmp ((const char *) size_node->name, "size") != 0)
	  continue;

	xmlChar *content = xmlNodeGetContent (size_node);
	if (content != NULL) {
	  gchar *path = g_strstrip (g_strdup ((const gchar *) content));
	  xmlFree (content);
	  if (g_file_test (path, G_FILE_TEST_IS_REGULAR)) {
	    xmlChar *w_prop = xmlGetProp (size_node, BAD_CAST "width");
	    xmlChar *h_prop = xmlGetProp (size_node, BAD_CAST "height");
	    gint w = w_prop ? atoi ((const char *) w_prop) : 0;
	    gint h = h_prop ? atoi ((const char *) h_prop) : 0;
	    xmlFree (w_prop);
	    xmlFree (h_prop);

	    gdouble score = 1000.0;
	    if (w > 0 && h > 0) {
	      gdouble aspect_diff = fabs (((gdouble) w / (gdouble) h) - screen_ratio);
	      gdouble size_diff = (fabs ((gdouble) (w - screen_w)) +
				   fabs ((gdouble) (h - screen_h))) /
				  (gdouble) (screen_w + screen_h);
	      score = aspect_diff * 10.0 + size_diff;
	    }
	    if (best_path == NULL || score < best_score) {
	      g_free (best_path);
	      best_path = path;
	      best_score = score;
	      path = NULL;
	    }
	  }
	  g_free (path);
	}
      }

      /* Fallback: plain image path directly inside <file>...</file> */
      if (best_path == NULL) {
	xmlChar *content = xmlNodeGetContent (child);
	if (content != NULL) {
	  gchar *path = g_strstrip (g_strdup ((const gchar *) content));
	  xmlFree (content);
	  if (g_file_test (path, G_FILE_TEST_IS_REGULAR)) {
	    best_path = path;
	  } else {
	    g_free (path);
	  }
	}
      }

      if (best_path != NULL)
	break;
    }

    if (best_path != NULL)
      break;
  }

  xmlFreeDoc (doc);
  return best_path;
}

static gboolean
gnome_wp_options_is_valid (const gchar *options)
{
  if (options == NULL)
    return FALSE;
  return !strcmp (options, "wallpaper") ||
	 !strcmp (options, "centered") ||
	 !strcmp (options, "scaled") ||
	 !strcmp (options, "stretched") ||
	 !strcmp (options, "none");
}

static gboolean gnome_wp_xml_get_bool (const xmlNode * parent,
				       const gchar * prop_name) {
  gchar * prop;
  gboolean ret_val = FALSE;

  g_return_val_if_fail (parent != NULL, FALSE);
  g_return_val_if_fail (prop_name != NULL, FALSE);

  prop = (gchar *) xmlGetProp ((xmlNode *) parent, BAD_CAST prop_name);
  if (prop != NULL) {
    if (!g_ascii_strcasecmp (prop, "true") || !g_ascii_strcasecmp (prop, "1")) {
      ret_val = TRUE;
    } else {
      ret_val = FALSE;
    }
    xmlFree (prop);
  }

  return ret_val;
}

static void gnome_wp_xml_set_bool (const xmlNode * parent,
				   const gchar * prop_name, gboolean value) {
  g_return_if_fail (parent != NULL);
  g_return_if_fail (prop_name != NULL);

  if (value) {
    xmlSetProp ((xmlNode *) parent, BAD_CAST prop_name, BAD_CAST "true");
  } else {
    xmlSetProp ((xmlNode *) parent, BAD_CAST prop_name, BAD_CAST "false");
  }
}

static void gnome_wp_load_legacy (GnomeWPCapplet * capplet) {
  FILE * fp;
  gchar * foo, * filename;

  filename = g_build_filename (g_get_home_dir (), ".gnome2",
			       "wallpapers.list", NULL);

  if (g_file_test (filename, G_FILE_TEST_EXISTS)) {
    if ((fp = fopen (filename, "r")) != NULL) {
      foo = (gchar *) g_malloc (sizeof (gchar) * 4096);
      while (fgets (foo, 4096, fp)) {
	GnomeWPItem * item;

	if (foo[strlen (foo) - 1] == '\n') {
	  foo[strlen (foo) - 1] = '\0';
	}
	
	item = g_hash_table_lookup (capplet->wphash, foo);
	if (item != NULL) {
	  continue;
	}

	if (!g_file_test (foo, G_FILE_TEST_EXISTS)) {
	  continue;
	}

	item = gnome_wp_item_new (foo, capplet->wphash, capplet->thumbs);
	if (item != NULL && item->fileinfo == NULL) {
	  gnome_wp_item_free (item);
	}
      }
      fclose (fp);
      g_free (foo);
    }
  }
  g_free (filename);
}

static void gnome_wp_xml_load_xml (GnomeWPCapplet * capplet,
				   const gchar * filename) {
  xmlDoc * wplist;
  xmlNode * root, * list, * wpa;
  gchar * nodelang;
  const gchar * const * syslangs;
  GdkColor color1, color2;
  GnomeWPItem * item;
  gint i;

#if GLIB_CHECK_VERSION (2, 6, 0)
  syslangs = g_get_language_names ();
#endif

  wplist = xmlParseFile (filename);
  if (wplist == NULL) {
    return;
  }

  root = xmlDocGetRootElement (wplist);
  if (root == NULL) {
    xmlFreeDoc (wplist);
    return;
  }

  for (list = root->children; list != NULL; list = list->next) {
    if (!strcmp ((const char*) list->name, "wallpaper")) {
      GnomeWPItem * wp;

      wp = g_new0 (GnomeWPItem, 1);

      wp->deleted = gnome_wp_xml_get_bool (list, "deleted");

      for (wpa = list->children; wpa != NULL; wpa = wpa->next) {
	if (wpa->type != XML_ELEMENT_NODE) {
	  continue;
	}
	if (!strcmp ((const char*) wpa->name, "filename")) {
	  if (wpa->last != NULL && wpa->last->content != NULL) {
	    wp->filename = g_strdup (g_strstrip ((gchar *) wpa->last->content));
	  } else {
	    break;
	  }
	} else if (!strcmp ((const char*) wpa->name, "name")) {
	  if (wpa->last != NULL && wpa->last->content != NULL) {
	    nodelang = (char*) xmlNodeGetLang (wpa->last);

	    if (wp->name == NULL && nodelang == NULL) {
	       wp->name = g_strdup (g_strstrip ((gchar *) wpa->last->content));
            } else if (nodelang != NULL) {
	       for (i = 0; syslangs[i] != NULL; i++) {
	         if (!strcmp (syslangs[i], nodelang)) {
	           g_free (wp->name);
	           wp->name = g_strdup (g_strstrip ((gchar *) wpa->last->content));
	         }
	       }
	    }

	    xmlFree (nodelang);
	  } else {
	    break;
	  }
	} else if (!strcmp ((const char*) wpa->name, "imguri")) {
	  if (wpa->last != NULL) {
	    wp->imguri = g_strdup (g_strstrip ((gchar *) wpa->last->content));
	  }
	} else if (!strcmp ((const char*) wpa->name, "options")) {
	  if (wpa->last != NULL) {
	    wp->options = g_strdup (g_strstrip ((gchar *) wpa->last->content));
	  } else {
	    wp->options = gconf_client_get_string (capplet->client,
						   WP_OPTIONS_KEY, NULL);
	  }
	} else if (!strcmp ((const char*) wpa->name, "shade_type")) {
	  if (wpa->last != NULL) {
	    wp->shade_type = g_strdup (g_strstrip ((gchar *) wpa->last->content));
	  }
	} else if (!strcmp ((const char*) wpa->name, "pcolor")) {
	  if (wpa->last != NULL) {
	    wp->pri_color = g_strdup (g_strstrip ((gchar *) wpa->last->content));
	  }
	} else if (!strcmp ((const char*) wpa->name, "scolor")) {
	  if (wpa->last != NULL) {
	    wp->sec_color = g_strdup (g_strstrip ((gchar *) wpa->last->content));
	  }
	} else if (!strcmp ((const char*) wpa->name, "text")) {
	  /* Do nothing here, libxml2 is being weird */
	} else {
	  g_warning ("Unknown Tag: %s\n", wpa->name);
	}
      }

      /* Resolve GNOME 2.22+ XML <background> wrappers (e.g. Debian desktop-base)
       * to a concrete image file so previews, dimensions, and wallpaper apply work. */
      if (wp->filename != NULL &&
	  g_str_has_suffix (wp->filename, ".xml")) {
	gchar *resolved = gnome_wp_xml_resolve_background_xml (wp->filename);
	if (resolved == NULL) {
	  gnome_wp_item_free (wp);
	  continue;
	}
	g_free (wp->filename);
	wp->filename = resolved;
      }

      /* Make sure we don't already have this one and that filename exists */
      if (wp->filename != NULL) {
	item = g_hash_table_lookup (capplet->wphash, wp->filename);

	if (item != NULL) {
	  gnome_wp_item_free (wp);
	  continue;
	}
      } else {
	gnome_wp_item_free (wp);
	continue;
      }

      /* Normalize unsupported options (such as GNOME 2.28+ "zoom") to "scaled". */
      if (!gnome_wp_options_is_valid (wp->options)) {
	g_free (wp->options);
	wp->options = g_strdup ("scaled");
      }

      /* Verify the colors and alloc some GdkColors here */
      if (wp->shade_type == NULL) {
	wp->shade_type = gconf_client_get_string (capplet->client,
						  WP_SHADING_KEY, NULL);
	if (wp->shade_type == NULL) {
	  wp->shade_type = g_strdup ("solid");
	}
      }
      if (wp->pri_color == NULL) {
	wp->pri_color = gconf_client_get_string (capplet->client,
						 WP_PCOLOR_KEY, NULL);
	if (wp->pri_color == NULL) {
	  wp->pri_color = g_strdup ("#000000");
	}
      }
      if (wp->sec_color == NULL) {
	wp->sec_color = gconf_client_get_string (capplet->client,
						 WP_SCOLOR_KEY, NULL);
	if (wp->sec_color == NULL) {
	  wp->sec_color = g_strdup ("#000000");
	}
      }
      gdk_color_parse (wp->pri_color, &color1);
      gdk_color_parse (wp->sec_color, &color2);

      wp->pcolor = gdk_color_copy (&color1);
      wp->scolor = gdk_color_copy (&color2);

      if ((wp->filename != NULL &&
	   g_file_test (wp->filename, G_FILE_TEST_EXISTS)) ||
	  !strcmp (wp->filename, "(none)")) {
	wp->fileinfo = gnome_wp_info_new (wp->filename, capplet->thumbs);
	if (wp->fileinfo == NULL) {
	  gnome_wp_item_free (wp);
	  continue;
	}

	if (wp->name == NULL || !strcmp (wp->filename, "(none)")) {
	  g_free (wp->name);
	  wp->name = g_strdup (wp->fileinfo->name);
	}

	gnome_wp_item_update_description (wp);
	g_hash_table_insert (capplet->wphash, g_strdup (wp->filename), wp);
      } else {
	gnome_wp_item_free (wp);
      }
    }
  }
  xmlFreeDoc (wplist);
}

static void gnome_wp_file_changed (GnomeVFSMonitorHandle * handle,
				   const gchar * monitor_uri,
				   const gchar * info_uri,
				   GnomeVFSMonitorEventType event_type,
				   GnomeWPCapplet * capplet) {
  gchar * filename;

  switch (event_type) {
  case GNOME_VFS_MONITOR_EVENT_CHANGED:
  case GNOME_VFS_MONITOR_EVENT_CREATED:
    filename = gnome_vfs_get_local_path_from_uri (info_uri);
    gnome_wp_xml_load_xml (capplet, filename);
    g_free (filename);
  default:
    break;
  }
}

void gnome_wp_xml_load_list (GnomeWPCapplet * capplet) {
  GnomeVFSMonitorHandle * handle;
  GList * list, * l;
  gchar * wpdbfile, * xdgdirslist;
  gchar ** xdgdirs;
  gint i;

  wpdbfile = g_build_filename (g_get_home_dir (),
			       ".gnome2",
			       "backgrounds.xml",
			       NULL);

  if (g_file_test (wpdbfile, G_FILE_TEST_EXISTS)) {
    gnome_wp_xml_load_xml (capplet, wpdbfile);
  } else {
    g_free (wpdbfile);
    wpdbfile = g_build_filename (g_get_home_dir (),
				 ".gnome2",
				 "wp-list.xml",
				 NULL);
    if (g_file_test (wpdbfile, G_FILE_TEST_EXISTS)) {
      gnome_wp_xml_load_xml (capplet, wpdbfile);
    }
  }
  g_free (wpdbfile);

  xdgdirslist = g_strdup (g_getenv ("XDG_DATA_DIRS"));
  if (xdgdirslist == NULL || strlen (xdgdirslist) == 0) {
    g_free (xdgdirslist);
    xdgdirslist = g_strdup ("/usr/local/share:/usr/share");
  }

  xdgdirs = g_strsplit (xdgdirslist, ":", -1);
  for (i = 0; xdgdirs && xdgdirs[i]; i++) {
    gchar * datadir;

    datadir = g_build_filename (xdgdirs[i], "gnome-background-properties",
				NULL);
    if (g_file_test (datadir, G_FILE_TEST_EXISTS | G_FILE_TEST_IS_DIR)) {
      gnome_vfs_directory_list_load (&list, datadir,
				     GNOME_VFS_FILE_INFO_DEFAULT |
				     GNOME_VFS_FILE_INFO_FOLLOW_LINKS);

      for (l = list; l != NULL; l = l->next) {
	GnomeVFSFileInfo * info = l->data;

	if (strcmp (".", info->name) != 0 && strcmp ("..", info->name) != 0) {
	  gchar * filename;

	  filename = g_build_filename (datadir, info->name, NULL);
	  gnome_wp_xml_load_xml (capplet, filename);
	  g_free (filename);
	}
      }
      gnome_vfs_file_info_list_free (list);

      gnome_vfs_monitor_add (&handle, datadir, GNOME_VFS_MONITOR_DIRECTORY,
			     (GnomeVFSMonitorCallback) gnome_wp_file_changed,
			     capplet);
    }
    g_free (datadir);
  }
  g_strfreev (xdgdirs);
  g_free (xdgdirslist);

  if (g_file_test (WALLPAPER_DATADIR, G_FILE_TEST_EXISTS | G_FILE_TEST_IS_DIR)) {
    gnome_vfs_directory_list_load (&list, WALLPAPER_DATADIR,
				   GNOME_VFS_FILE_INFO_DEFAULT |
				   GNOME_VFS_FILE_INFO_FOLLOW_LINKS);

    for (l = list; l != NULL; l = l->next) {
      GnomeVFSFileInfo * info = l->data;

      if (strcmp (".", info->name) != 0 && strcmp ("..", info->name) != 0) {
	gchar * filename;

	filename = g_build_filename (WALLPAPER_DATADIR, info->name, NULL);
	gnome_wp_xml_load_xml (capplet, filename);
	g_free (filename);
      }
    }
    gnome_vfs_file_info_list_free (list);

    gnome_vfs_monitor_add (&handle, WALLPAPER_DATADIR, GNOME_VFS_MONITOR_DIRECTORY,
			   (GnomeVFSMonitorCallback) gnome_wp_file_changed,
			   capplet);
  }

  gnome_wp_load_legacy (capplet);
}

static void gnome_wp_list_flatten (const gchar * key, GnomeWPItem * item,
				   GList ** list) {
  g_return_if_fail (key != NULL);
  g_return_if_fail (item != NULL);

  *list = g_list_append (*list, item);
}

void gnome_wp_xml_save_list (GnomeWPCapplet * capplet) {
  xmlDoc * wplist;
  xmlNode * root, * wallpaper;
  GList * list = NULL, * wp = NULL;
  gchar * wpfile;

  g_hash_table_foreach (capplet->wphash,
			(GHFunc) gnome_wp_list_flatten, &list);

  wpfile = g_build_filename (g_get_home_dir (),
			     "/.gnome2",
			     "backgrounds.xml",
			     NULL);

  xmlKeepBlanksDefault (0);

  wplist = xmlNewDoc (BAD_CAST "1.0");
  xmlCreateIntSubset (wplist, BAD_CAST "wallpapers", NULL, BAD_CAST "gnome-wp-list.dtd");
  root = xmlNewNode (NULL, BAD_CAST "wallpapers");
  xmlDocSetRootElement (wplist, root);

  for (wp = list; wp != NULL; wp = wp->next) {
    GnomeWPItem * wpitem = wp->data;

    wallpaper = xmlNewChild (root, NULL, BAD_CAST "wallpaper", NULL);
    gnome_wp_xml_set_bool (wallpaper, "deleted", wpitem->deleted);
    xmlNewTextChild (wallpaper, NULL, BAD_CAST "name", BAD_CAST wpitem->name);
    xmlNewTextChild (wallpaper, NULL, BAD_CAST "filename", BAD_CAST wpitem->filename);
    xmlNewTextChild (wallpaper, NULL, BAD_CAST "options", BAD_CAST wpitem->options);
    xmlNewTextChild (wallpaper, NULL, BAD_CAST "shade_type", BAD_CAST wpitem->shade_type);
    xmlNewTextChild (wallpaper, NULL, BAD_CAST "pcolor", BAD_CAST wpitem->pri_color);
    xmlNewTextChild (wallpaper, NULL, BAD_CAST "scolor", BAD_CAST wpitem->sec_color);
  }
  xmlSaveFormatFile (wpfile, wplist, 1);
  xmlFreeDoc (wplist);
  g_list_free (list);
  g_free (wpfile);
}

