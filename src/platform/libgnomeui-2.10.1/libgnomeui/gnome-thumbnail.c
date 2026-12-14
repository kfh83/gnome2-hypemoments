/*
 * gnome-thumbnail.c: Utilities for handling thumbnails
 *
 * Copyright (C) 2002 Red Hat, Inc.
 *
 * This file is part of the Gnome Library.
 *
 * The Gnome Library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Gnome Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with the Gnome Library; see the file COPYING.LIB.  If not,
 * write to the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 *
 * Author: Alexander Larsson <alexl@redhat.com>
 */

#include <config.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdlib.h>
#include <dirent.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <glib.h>
#include <stdio.h>
#include <pthread.h>
#include <libgnome/gnome-macros.h>
#include <libgnome/gnome-init.h>
#include <libgnomevfs/gnome-vfs-utils.h>
#include "gnome-vfs-util.h"
#include "gnome-thumbnail.h"
#include "gnome-gconf-ui.h"
#include "libgnomeuiP.h"
#include <gconf/gconf.h>
#include <gconf/gconf-client.h>

#ifdef HAVE_LIBJPEG
GdkPixbuf * _gnome_thumbnail_load_scaled_jpeg (const char *uri,
					       int         target_width,
					       int         target_height);
#endif

#define SECONDS_BETWEEN_STATS 10

struct _GnomeThumbnailFactoryPrivate {
  char *application;
  GnomeThumbnailSize size;

  GHashTable *existing_thumbs;
  time_t read_existing_mtime;
  long last_existing_time;
  
  GHashTable *failed_thumbs;
  time_t read_failed_mtime;
  long last_failed_time;

  pthread_mutex_t lock;

  GHashTable *scripts_hash;
  guint thumbnailers_notify;
  guint reread_scheduled;
};

struct ThumbnailInfo {
  time_t mtime;
  char *uri;
};

GNOME_CLASS_BOILERPLATE (GnomeThumbnailFactory,
			 gnome_thumbnail_factory,
			 GObject, G_TYPE_OBJECT);

static void gnome_thumbnail_factory_instance_init (GnomeThumbnailFactory      *factory);
static void gnome_thumbnail_factory_class_init    (GnomeThumbnailFactoryClass *class);


static void
thumbnail_info_free (gpointer data)
{
  struct ThumbnailInfo *info = data;

  if (info)
    {
      g_free (info->uri);
      g_free (info);
    }
}

static void
gnome_thumbnail_factory_finalize (GObject *object)
{
  GnomeThumbnailFactory *factory;
  GnomeThumbnailFactoryPrivate *priv;
  GConfClient *client;
  
  factory = GNOME_THUMBNAIL_FACTORY (object);

  priv = factory->priv;
  
  g_free (priv->application);
  priv->application = NULL;

  if (priv->reread_scheduled != 0) {
    g_source_remove (priv->reread_scheduled);
    priv->reread_scheduled = 0;
  }

  if (priv->thumbnailers_notify != 0) {
    client = gconf_client_get_default ();
    gconf_client_notify_remove (client, priv->thumbnailers_notify);
    priv->thumbnailers_notify = 0;
    g_object_unref (client);
  }
  
  if (priv->existing_thumbs)
    {
      g_hash_table_destroy (priv->existing_thumbs);
      priv->existing_thumbs = NULL;
    }
  
  if (priv->failed_thumbs)
    {
      g_hash_table_destroy (priv->failed_thumbs);
      priv->failed_thumbs = NULL;
    }

  if (priv->scripts_hash)
    {
      g_hash_table_destroy (priv->scripts_hash);
      priv->scripts_hash = NULL;
    }
  
  g_free (priv);
  factory->priv = NULL;
  
  if (G_OBJECT_CLASS (parent_class)->finalize)
    (* G_OBJECT_CLASS (parent_class)->finalize) (object);
}

static guint
md5_hash (gconstpointer key)
{
  const char *digest = key;

  return *(guint *)digest;
}

static gboolean
md5_equal (gconstpointer  a,
	   gconstpointer  b)
{
  const char *digest_a = a;
  const char *digest_b = b;
  int i;

  for (i = 0; i < 16; i++)
    {
      if (digest_a[i] != digest_b[i])
	return FALSE;
    }

  return TRUE;
}

/* Must be called on main thread */
static GHashTable *
read_scripts (void)
{
  GHashTable *scripts_hash;
  GConfClient *client;
  GSList *subdirs, *l;
  char *subdir, *enable, *escape, *commandkey, *command, *mimetype;

  client = gconf_client_get_default ();

  if (gconf_client_get_bool (client,
			     "/desktop/gnome/thumbnailers/disable_all",
			     NULL))
    {
      g_object_unref (G_OBJECT (client));
      return NULL;
    }
  
  scripts_hash = g_hash_table_new_full (g_str_hash,
					g_str_equal,
					g_free, g_free);

  
  subdirs = gconf_client_all_dirs (client, "/desktop/gnome/thumbnailers", NULL);

  for (l = subdirs; l != NULL; l = l->next)
    {
      subdir = l->data;

      enable = g_strdup_printf ("%s/enable", subdir);
      if (gconf_client_get_bool (client,
				 enable,
				 NULL))
	{
	  commandkey = g_strdup_printf ("%s/command", subdir);
	  command = gconf_client_get_string (client, commandkey, NULL);
	  g_free (commandkey);

	  if (command != NULL) {
	    mimetype = strrchr (subdir, '/');
	    if (mimetype != NULL)
	      {
		mimetype++; /* skip past slash */
		
		/* Convert '@' to slash in mimetype */
		escape = strchr (mimetype, '@');
		if (escape != NULL)
		  *escape = '/';
		
		g_hash_table_insert (scripts_hash,
				     g_strdup (mimetype), command);
	      }
	    else
	      {
		g_free (command);
	      }
	  }
	}
      g_free (enable);
      
      g_free (subdir);
    }
  
  g_slist_free(subdirs);

  g_object_unref (G_OBJECT (client));
  
  return scripts_hash;
}


/* Must be called on main thread */
static void
gnome_thumbnail_factory_reread_scripts (GnomeThumbnailFactory *factory)
{
  GnomeThumbnailFactoryPrivate *priv = factory->priv;
  GHashTable *scripts_hash;

  scripts_hash = read_scripts ();

  pthread_mutex_lock (&priv->lock);

  if (priv->scripts_hash != NULL)
    g_hash_table_destroy (priv->scripts_hash);
  
  priv->scripts_hash = scripts_hash;
  
  pthread_mutex_unlock (&priv->lock);
}

static gboolean
reread_idle_callback (gpointer user_data)
{
  GnomeThumbnailFactory *factory = user_data;
  GnomeThumbnailFactoryPrivate *priv = factory->priv;

  gnome_thumbnail_factory_reread_scripts (factory);

  pthread_mutex_lock (&priv->lock);
  priv->reread_scheduled = 0;
  pthread_mutex_unlock (&priv->lock);
   
  return FALSE;
}

static void
schedule_reread (GConfClient* client,
		 guint cnxn_id,
		 GConfEntry *entry,
		 gpointer user_data)
{
  GnomeThumbnailFactory *factory = user_data;
  GnomeThumbnailFactoryPrivate *priv = factory->priv;

  pthread_mutex_lock (&priv->lock);

  if (priv->reread_scheduled == 0)
    {
      priv->reread_scheduled = g_idle_add (reread_idle_callback,
					   factory);
    }
  
  pthread_mutex_unlock (&priv->lock);
}


static void
gnome_thumbnail_factory_instance_init (GnomeThumbnailFactory *factory)
{
  GConfClient *client;
  GnomeThumbnailFactoryPrivate *priv;
  
  factory->priv = g_new0 (GnomeThumbnailFactoryPrivate, 1);

  priv = factory->priv;

  priv->size = GNOME_THUMBNAIL_SIZE_NORMAL;
  priv->application = g_strdup ("gnome-thumbnail-factory");
  
  priv->existing_thumbs = g_hash_table_new_full (md5_hash,
						 md5_equal,
						 g_free, thumbnail_info_free);
  priv->failed_thumbs = g_hash_table_new_full (md5_hash,
					       md5_equal,
					       g_free, NULL);
  
  priv->scripts_hash = NULL;
  
  pthread_mutex_init (&factory->priv->lock, NULL);

  gnome_thumbnail_factory_reread_scripts (factory);

  client = gconf_client_get_default ();
  gconf_client_add_dir (client,
			"/desktop/gnome",
			GCONF_CLIENT_PRELOAD_NONE, NULL);

  priv->thumbnailers_notify = gconf_client_notify_add (client, "/desktop/gnome/thumbnailers",
						       schedule_reread, factory, NULL,
						       NULL);

  g_object_unref (G_OBJECT (client));
}

static void
gnome_thumbnail_factory_class_init (GnomeThumbnailFactoryClass *class)
{
  GObjectClass *gobject_class;

  gobject_class = G_OBJECT_CLASS (class);
	
  gobject_class->finalize = gnome_thumbnail_factory_finalize;
}

/**
 * gnome_thumbnail_factory_new:
 * @size: The thumbnail size to use
 *
 * Creates a new #GnomeThumbnailFactory.
 *
 * This function must be called on the main thread.
 * 
 * Return value: a new #GnomeThumbnailFactory
 **/
GnomeThumbnailFactory *
gnome_thumbnail_factory_new (GnomeThumbnailSize size)
{
  GnomeThumbnailFactory *factory;
  
  factory = g_object_new (GNOME_TYPE_THUMBNAIL_FACTORY, NULL);
  
  factory->priv->size = size;
  
  return factory;
}

static void
thumb_md5 (const char *string, unsigned char digest[16])
{
  GChecksum *checksum;
  gsize length = 16;

  checksum = g_checksum_new (G_CHECKSUM_MD5);
  g_checksum_update (checksum, (const guchar *) string, -1);
  g_checksum_get_digest (checksum, digest, &length);
  g_checksum_free (checksum);
}

static char *
thumb_digest_to_ascii (unsigned char digest[16])
{
  static const char hex_digits[] = "0123456789abcdef";
  char *res;
  int i;
  
  res = g_malloc (33);
  
  for (i = 0; i < 16; i++) {
    res[2*i] = hex_digits[digest[i] >> 4];
    res[2*i+1] = hex_digits[digest[i] & 0xf];
  }
  
  res[32] = 0;
  
  return res;
}

static void
thumb_digest_from_ascii (const char *ascii, unsigned char digest[16])
{
  int i;

  for (i = 0; i < 16; i++)
    {
      digest[i] =
	g_ascii_xdigit_value (ascii[2*i]) << 4 |
	g_ascii_xdigit_value (ascii[2*i + 1]);
    }
}

static gboolean
remove_all (gpointer key,
	    gpointer value,
	    gpointer user_data)
{
  return TRUE;
}

static void
read_md5_dir (const char *path, GHashTable *hash_table)
{
  DIR *dir;
  struct dirent *dirent;
  unsigned char *digest;

  /* Remove all current thumbs */
  g_hash_table_foreach_remove (hash_table,
			       remove_all,
			       NULL);
  
  dir = opendir (path);

  if (dir)
    {
      while ((dirent = readdir (dir)) != NULL)
	{
	  if (strlen (dirent->d_name) == 36 &&
	      strcmp (dirent->d_name + 32, ".png") == 0)
	    {
	      digest = g_malloc (16);
	      thumb_digest_from_ascii (dirent->d_name, digest);
	      g_hash_table_insert (hash_table, digest, NULL);
	    }
	}
      closedir (dir);
    }
}

static void
gnome_thumbnail_factory_ensure_uptodate (GnomeThumbnailFactory *factory)
{
  char *path;
  struct timeval tv;
  struct stat statbuf;
  GnomeThumbnailFactoryPrivate *priv = factory->priv;

  gettimeofday (&tv, NULL);
  
  if (priv->last_existing_time != 0)
    {
      /* Shortcut to not stat on every lookup */
      if (tv.tv_sec >= priv->last_existing_time &&
	  tv.tv_sec < priv->last_existing_time + SECONDS_BETWEEN_STATS)
	return;
    }
  
  priv->last_existing_time = tv.tv_sec;
      
  path = g_build_filename (g_get_home_dir (),
			   ".thumbnails",
			   (priv->size == GNOME_THUMBNAIL_SIZE_NORMAL)?"normal":"large",
			   NULL);
  
  if (stat(path, &statbuf) != 0)
    {
      g_free (path);
      return;
    }
  
  if (statbuf.st_mtime == priv->read_existing_mtime)
    {
      g_free (path);
      return;
    }

  priv->read_existing_mtime = statbuf.st_mtime;

  read_md5_dir (path, priv->existing_thumbs);

  g_free (path);
}

static struct ThumbnailInfo *
load_thumbnail_info (const char *path)
{
  struct ThumbnailInfo *info;
  GdkPixbuf *pixbuf;
  const char *thumb_uri, *thumb_mtime_str;

  pixbuf = gdk_pixbuf_new_from_file (path, NULL);

  if (pixbuf == NULL)
    return NULL;
  
  thumb_uri = gdk_pixbuf_get_option (pixbuf, "tEXt::Thumb::URI");
  thumb_mtime_str = gdk_pixbuf_get_option (pixbuf, "tEXt::Thumb::MTime");

  if (thumb_uri == NULL ||
      thumb_mtime_str == NULL)
    {
      g_object_unref (pixbuf);
      return NULL;
    }

  info = g_new0 (struct ThumbnailInfo, 1);
  
  info->uri = g_strdup (thumb_uri);
  info->mtime = atol (thumb_mtime_str);

  g_object_unref (pixbuf);
  
  return info;
}

static void
gnome_thumbnail_factory_ensure_failed_uptodate (GnomeThumbnailFactory *factory)
{
  char *path;
  struct timeval tv;
  struct stat statbuf;
  GnomeThumbnailFactoryPrivate *priv = factory->priv;

  gettimeofday (&tv, NULL);
  if (priv->last_failed_time != 0)
    {
      if (tv.tv_sec >= priv->last_failed_time &&
	  tv.tv_sec < priv->last_failed_time + SECONDS_BETWEEN_STATS)
	return;
    }

  path = g_build_filename (g_get_home_dir (),
			   ".thumbnails/fail/",
			   factory->priv->application,
			   NULL);
  
  if (stat(path, &statbuf) != 0)
    {
      g_free (path);
      return;
    }
  
  if (statbuf.st_mtime == priv->read_failed_mtime)
    {
      g_free (path);
      return;
    }

  priv->read_failed_mtime = statbuf.st_mtime;
  priv->last_failed_time = tv.tv_sec;

  read_md5_dir (path, priv->failed_thumbs);

  g_free (path);
}

/**
 * gnome_thumbnail_factory_lookup:
 * @factory: a #GnomeThumbnailFactory
 * @uri: the uri of a file
 * @mtime: the mtime of the file
 *
 * Tries to locate an existing thumbnail for the file specified.
 *
 * Usage of this function is threadsafe.
 *
 * Return value: The absolute path of the thumbnail, or %NULL if none exist
 **/
char *
gnome_thumbnail_factory_lookup (GnomeThumbnailFactory *factory,
				const char            *uri,
				time_t                 mtime)
{
  GnomeThumbnailFactoryPrivate *priv = factory->priv;
  unsigned char digest[16];
  char *path, *md5, *file;
  gpointer value;
  struct ThumbnailInfo *info;

  pthread_mutex_lock (&priv->lock);

  gnome_thumbnail_factory_ensure_uptodate (factory);

  thumb_md5 (uri, digest);

  if (g_hash_table_lookup_extended (priv->existing_thumbs,
				    digest, NULL, &value))
    {
      md5 = thumb_digest_to_ascii (digest);
      file = g_strconcat (md5, ".png", NULL);
      g_free (md5);
  
      path = g_build_filename (g_get_home_dir (),
			       ".thumbnails",
			       (priv->size == GNOME_THUMBNAIL_SIZE_NORMAL)?"normal":"large",
			       file,
			       NULL);
      g_free (file);

      if (value == NULL)
	{
	  info = load_thumbnail_info (path);
	  if (info)
	    {
	      unsigned char *key;
	      key = g_malloc (16);
	      memcpy (key, digest, 16);
	      g_hash_table_insert (priv->existing_thumbs, key, info);
	    }
	}
      else
	info = value;

      if (info &&
	  info->mtime == mtime &&
	  strcmp (info->uri, uri) == 0)
	{
	  pthread_mutex_unlock (&priv->lock);
	  return path;
	}
      
      g_free (path);
    }

  pthread_mutex_unlock (&priv->lock);
  
  return NULL;
}

/**
 * gnome_thumbnail_factory_has_valid_failed_thumbnail:
 * @factory: a #GnomeThumbnailFactory
 * @uri: the uri of a file
 * @mtime: the mtime of the file
 *
 * Tries to locate an failed thumbnail for the file specified. Writing
 * and looking for failed thumbnails is important to avoid to try to
 * thumbnail e.g. broken images several times.
 *
 * Usage of this function is threadsafe.
 *
 * Return value: TRUE if there is a failed thumbnail for the file
 **/
gboolean
gnome_thumbnail_factory_has_valid_failed_thumbnail (GnomeThumbnailFactory *factory,
						    const char            *uri,
						    time_t                 mtime)
{
  GnomeThumbnailFactoryPrivate *priv = factory->priv;
  unsigned char digest[16];
  char *path, *file, *md5;
  GdkPixbuf *pixbuf;
  gboolean res;

  res = FALSE;

  pthread_mutex_lock (&priv->lock);

  gnome_thumbnail_factory_ensure_failed_uptodate (factory);
  
  thumb_md5 (uri, digest);
  
  if (g_hash_table_lookup_extended (factory->priv->failed_thumbs,
				    digest, NULL, NULL))
    {
        md5 = thumb_digest_to_ascii (digest);
	file = g_strconcat (md5, ".png", NULL);
	g_free (md5);

	path = g_build_filename (g_get_home_dir (),
				 ".thumbnails/fail",
				 factory->priv->application,
				 file,
				 NULL);
	g_free (file);

	pixbuf = gdk_pixbuf_new_from_file (path, NULL);
	g_free (path);

	if (pixbuf)
	  {
	    res = gnome_thumbnail_is_valid (pixbuf, uri, mtime);
	    g_object_unref (pixbuf);
	  }
    }

  pthread_mutex_unlock (&priv->lock);
  
  return res;
}

gboolean
_gnome_mimetype_supported_by_gdk_pixbuf (const char *mime_type)
{
	guint i;
	static gsize initialized = 0;
	static GHashTable *formats_hash = NULL;

	if (g_once_init_enter (&initialized)) {
		GSList *formats, *list;
		
		formats_hash = g_hash_table_new (g_str_hash, g_str_equal);

		formats = gdk_pixbuf_get_formats ();
		list = formats;
		
		while (list) {
			GdkPixbufFormat *format = list->data;
			gchar **mime_types;
			
			mime_types = gdk_pixbuf_format_get_mime_types (format);

			for (i = 0; mime_types[i] != NULL; i++)
				g_hash_table_insert (formats_hash,
						     (gpointer) g_strdup (mime_types[i]),
						     GUINT_TO_POINTER (1));	
				
			g_strfreev (mime_types);
			list = list->next;
		}
		g_slist_free (formats);
		g_once_init_leave (&initialized, 1);
	}

	if (g_hash_table_lookup (formats_hash, mime_type))
		return TRUE;

	return FALSE;
}

/* The command that makes thumbnails of a type, or NULL. The main thread can replace the table at any time. */
static char *
lookup_script (GnomeThumbnailFactory *factory,
	       const char            *mime_type)
{
  GnomeThumbnailFactoryPrivate *priv = factory->priv;
  char *script = NULL;

  pthread_mutex_lock (&priv->lock);
  if (priv->scripts_hash != NULL)
    script = g_strdup (g_hash_table_lookup (priv->scripts_hash, mime_type));
  pthread_mutex_unlock (&priv->lock);

  return script;
}

/**
 * gnome_thumbnail_factory_can_thumbnail:
 * @factory: a #GnomeThumbnailFactory
 * @uri: the uri of a file
 * @mime_type: the mime type of the file
 * @mtime: the mtime of the file
 *
 * Returns TRUE if this GnomeIconFactory can (at least try) to thumbnail
 * this file. Thumbnails or files with failed thumbnails won't be thumbnailed.
 *
 * Usage of this function is threadsafe.
 *
 * Return value: TRUE if the file can be thumbnailed
 **/
gboolean
gnome_thumbnail_factory_can_thumbnail (GnomeThumbnailFactory *factory,
				       const char            *uri,
				       const char            *mime_type,
				       time_t                 mtime)
{
  gboolean supported;
  char *script;

  /* Don't thumbnail thumbnails */
  if (uri &&
      strncmp (uri, "file:/", 6) == 0 &&
      strstr (uri, "/.thumbnails/") != NULL)
    return FALSE;
  
  if (mime_type == NULL)
    return FALSE;

  supported = _gnome_mimetype_supported_by_gdk_pixbuf (mime_type);
  if (!supported)
    {
      script = lookup_script (factory, mime_type);
      supported = script != NULL;
      g_free (script);
    }

  return supported &&
	 !gnome_thumbnail_factory_has_valid_failed_thumbnail (factory, uri, mtime);
}

static char *
expand_thumbnailing_script (const char *script,
			    const int   size, 
			    const char *inuri,
			    const char *outfile)
{
  GString *str;
  const char *p, *last;
  char *localfile, *quoted;
  gboolean got_in;

  str = g_string_new (NULL);
  
  got_in = FALSE;
  last = script;
  while ((p = strchr (last, '%')) != NULL)
    {
      g_string_append_len (str, last, p - last);
      p++;

      switch (*p) {
      case 'u':
	quoted = g_shell_quote (inuri);
	g_string_append (str, quoted);
	g_free (quoted);
	got_in = TRUE;
	p++;
	break;
      case 'i':
	localfile = gnome_vfs_get_local_path_from_uri (inuri);
	if (localfile)
	  {
	    quoted = g_shell_quote (localfile);
	    g_string_append (str, quoted);
	    got_in = TRUE;
	    g_free (quoted);
	    g_free (localfile);
	  }
	p++;
	break;
      case 'o':
	quoted = g_shell_quote (outfile);
	g_string_append (str, quoted);
	g_free (quoted);
	p++;
	break;
      case 's':
	g_string_append_printf (str, "%d", size);
	p++;
	break;
      case '%':
	g_string_append_c (str, '%');
	p++;
	break;
      case 0:
      default:
	break;
      }
      last = p;
    }
  g_string_append (str, last);

  if (got_in)
    return g_string_free (str, FALSE);

  g_string_free (str, TRUE);
  return NULL;
}


/**
 * gnome_thumbnail_factory_generate_thumbnail:
 * @factory: a #GnomeThumbnailFactory
 * @uri: the uri of a file
 * @mime_type: the mime type of the file
 *
 * Tries to generate a thumbnail for the specified file. If it succeeds
 * it returns a pixbuf that can be used as a thumbnail.
 *
 * Usage of this function is threadsafe.
 *
 * Return value: thumbnail pixbuf if thumbnailing succeeded, %NULL otherwise
 **/
GdkPixbuf *
gnome_thumbnail_factory_generate_thumbnail (GnomeThumbnailFactory *factory,
					    const char            *uri,
					    const char            *mime_type)
{
  GdkPixbuf *pixbuf, *scaled;
  char *script, *expanded_script;
  int width, height, size;
  double scale;
  int exit_status;
  char *tmpname;
  
  size = 128;
  if (factory->priv->size == GNOME_THUMBNAIL_SIZE_LARGE)
    size = 256;

  pixbuf = NULL;

  script = lookup_script (factory, mime_type);
  
  if (script)
    {
      int fd;

      fd = g_file_open_tmp (".gnome_thumbnail.XXXXXX", &tmpname, NULL);

      if (fd != -1)
	{
	  close (fd);

	  expanded_script = expand_thumbnailing_script (script, size, uri, tmpname);
	  if (expanded_script != NULL &&
	      g_spawn_command_line_sync (expanded_script,
					 NULL, NULL, &exit_status, NULL) &&
	      exit_status == 0)
	    {
	      pixbuf = gdk_pixbuf_new_from_file (tmpname, NULL);
	    }
	  g_free (expanded_script);
	  
	  unlink(tmpname);
	  g_free (tmpname);
	}
      g_free (script);
    }

  /* Fall back to gdk-pixbuf */
  if (pixbuf == NULL)
    {
#ifdef HAVE_LIBJPEG
      if (strcmp (mime_type, "image/jpeg") == 0)
	pixbuf = _gnome_thumbnail_load_scaled_jpeg (uri, size, size);
      else
#endif
	pixbuf = gnome_gdk_pixbuf_new_from_uri (uri);
    }
      
  if (pixbuf == NULL)
    return NULL;

  width = gdk_pixbuf_get_width (pixbuf);
  height = gdk_pixbuf_get_height (pixbuf);

  if (width > size || height > size)
    {
      scale = (double)size / MAX (width, height);

      scaled = gnome_thumbnail_scale_down_pixbuf (pixbuf,
						  MAX (floor (width * scale + 0.5), 1),
						  MAX (floor (height * scale + 0.5), 1));

      g_object_unref (pixbuf);
      pixbuf = scaled;
    }
  
  return pixbuf;
}

static gboolean
make_thumbnail_dirs (GnomeThumbnailFactory *factory)
{
  char *thumbnail_dir;
  char *image_dir;
  gboolean res;

  res = FALSE;

  thumbnail_dir = g_build_filename (g_get_home_dir (),
				    ".thumbnails",
				    NULL);
  if (!g_file_test (thumbnail_dir, G_FILE_TEST_IS_DIR))
    {
      mkdir (thumbnail_dir, 0700);
      res = TRUE;
    }

  image_dir = g_build_filename (thumbnail_dir,
				(factory->priv->size == GNOME_THUMBNAIL_SIZE_NORMAL)?"normal":"large",
				NULL);
  if (!g_file_test (image_dir, G_FILE_TEST_IS_DIR))
    {
      mkdir (image_dir, 0700);
      res = TRUE;
    }

  g_free (thumbnail_dir);
  g_free (image_dir);
  
  return res;
}

static gboolean
make_thumbnail_fail_dirs (GnomeThumbnailFactory *factory)
{
  char *thumbnail_dir;
  char *fail_dir;
  char *app_dir;
  gboolean res;

  res = FALSE;

  thumbnail_dir = g_build_filename (g_get_home_dir (),
				    ".thumbnails",
				    NULL);
  if (!g_file_test (thumbnail_dir, G_FILE_TEST_IS_DIR))
    {
      mkdir (thumbnail_dir, 0700);
      res = TRUE;
    }

  fail_dir = g_build_filename (thumbnail_dir,
			       "fail",
			       NULL);
  if (!g_file_test (fail_dir, G_FILE_TEST_IS_DIR))
    {
      mkdir (fail_dir, 0700);
      res = TRUE;
    }

  app_dir = g_build_filename (fail_dir,
			      factory->priv->application,
			      NULL);
  if (!g_file_test (app_dir, G_FILE_TEST_IS_DIR))
    {
      mkdir (app_dir, 0700);
      res = TRUE;
    }

  g_free (thumbnail_dir);
  g_free (fail_dir);
  g_free (app_dir);
  
  return res;
}


/**
 * gnome_thumbnail_factory_save_thumbnail:
 * @factory: a #GnomeThumbnailFactory
 * @thumbnail: the thumbnail as a pixbuf 
 * @uri: the uri of a file
 * @original_mtime: the mime type of the file
 *
 * Saves @thumbnail at the right place. If the save fails a
 * failed thumbnail is written.
 *
 * Usage of this function is threadsafe.
 **/
void
gnome_thumbnail_factory_save_thumbnail (GnomeThumbnailFactory *factory,
					GdkPixbuf             *thumbnail,
					const char            *uri,
					time_t                 original_mtime)
{
  GnomeThumbnailFactoryPrivate *priv = factory->priv;
  unsigned char *digest;
  char *path, *md5, *file, *dir;
  char *tmp_path;
  int tmp_fd;
  char mtime_str[21];
  gboolean saved_ok;
  struct stat statbuf;
  struct ThumbnailInfo *info;
  
  pthread_mutex_lock (&priv->lock);
  
  gnome_thumbnail_factory_ensure_uptodate (factory);

  pthread_mutex_unlock (&priv->lock);
  
  digest = g_malloc (16);
  thumb_md5 (uri, digest);

  md5 = thumb_digest_to_ascii (digest);
  file = g_strconcat (md5, ".png", NULL);
  g_free (md5);
  
  dir = g_build_filename (g_get_home_dir (),
			  ".thumbnails",
			  (priv->size == GNOME_THUMBNAIL_SIZE_NORMAL)?"normal":"large",
			  NULL);
  
  path = g_build_filename (dir,
			   file,
			   NULL);
  g_free (file);

  tmp_path = g_strconcat (path, ".XXXXXX", NULL);

  tmp_fd = mkstemp (tmp_path);
  if (tmp_fd == -1 &&
      make_thumbnail_dirs (factory))
    {
      g_free (tmp_path);
      tmp_path = g_strconcat (path, ".XXXXXX", NULL);
      tmp_fd = mkstemp (tmp_path);
    }

  if (tmp_fd == -1)
    {
      gnome_thumbnail_factory_create_failed_thumbnail (factory, uri, original_mtime);
      g_free (dir);
      g_free (tmp_path);
      g_free (path);
      g_free (digest);
      return;
    }
  close (tmp_fd);
  
  g_snprintf (mtime_str, 21, "%lu",  original_mtime);
  saved_ok  = gdk_pixbuf_save (thumbnail,
			       tmp_path,
			       "png", NULL, 
			       "tEXt::Thumb::URI", uri,
			       "tEXt::Thumb::MTime", mtime_str,
			       "tEXt::Software", "GNOME::ThumbnailFactory",
			       NULL);
  if (saved_ok)
    {
      chmod (tmp_path, 0600);
      rename(tmp_path, path);

      info = g_new (struct ThumbnailInfo, 1);
      info->mtime = original_mtime;
      info->uri = g_strdup (uri);
      
      pthread_mutex_lock (&priv->lock);
      
      g_hash_table_insert (factory->priv->existing_thumbs, digest, info);
      /* Make sure we don't re-read the directory. We should be uptodate
       * with all previous changes du to the ensure_uptodate above.
       * There is still a small window here where we might miss exisiting
       * thumbnails, but that shouldn't matter. (we would just redo them or
       * catch them later).
       */
      if (stat(dir, &statbuf) == 0)
	factory->priv->read_existing_mtime = statbuf.st_mtime;
      
      pthread_mutex_unlock (&priv->lock);
    }
  else
    {
      unlink (tmp_path);
      g_free (digest);
      gnome_thumbnail_factory_create_failed_thumbnail (factory, uri, original_mtime);
    }

  g_free (dir);
  g_free (path);
  g_free (tmp_path);
}

/**
 * gnome_thumbnail_factory_create_failed_thumbnail:
 * @factory: a #GnomeThumbnailFactory
 * @uri: the uri of a file
 * @mtime: the mime type of the file
 *
 * Creates a failed thumbnail for the file so that we don't try
 * to re-thumbnail the file later.
 *
 * Usage of this function is threadsafe.
 **/
void
gnome_thumbnail_factory_create_failed_thumbnail (GnomeThumbnailFactory *factory,
						 const char            *uri,
						 time_t                 mtime)
{
  GnomeThumbnailFactoryPrivate *priv = factory->priv;
  unsigned char *digest;
  char *path, *md5, *file, *dir;
  char *tmp_path;
  int tmp_fd;
  char mtime_str[21];
  gboolean saved_ok;
  struct stat statbuf;
  GdkPixbuf *pixbuf;
  
  pthread_mutex_lock (&priv->lock);
  
  gnome_thumbnail_factory_ensure_failed_uptodate (factory);

  pthread_mutex_unlock (&priv->lock);

  digest = g_malloc (16);
  thumb_md5 (uri, digest);

  md5 = thumb_digest_to_ascii (digest);
  file = g_strconcat (md5, ".png", NULL);
  g_free (md5);
  
  dir = g_build_filename (g_get_home_dir (),
			  ".thumbnails/fail",
			  factory->priv->application,
			  NULL);
  
  path = g_build_filename (dir,
			   file,
			   NULL);
  g_free (file);

  tmp_path = g_strconcat (path, ".XXXXXX", NULL);

  tmp_fd = mkstemp (tmp_path);
  if (tmp_fd == -1 &&
      make_thumbnail_fail_dirs (factory))
    {
      g_free (tmp_path);
      tmp_path = g_strconcat (path, ".XXXXXX", NULL);
      tmp_fd = mkstemp (tmp_path);
    }

  if (tmp_fd == -1)
    {
      g_free (dir);
      g_free (tmp_path);
      g_free (path);
      g_free (digest);
      return;
    }
  close (tmp_fd);
  
  g_snprintf (mtime_str, 21, "%lu",  mtime);
  pixbuf = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, 1, 1);
  saved_ok  = gdk_pixbuf_save (pixbuf,
			       tmp_path,
			       "png", NULL, 
			       "tEXt::Thumb::URI", uri,
			       "tEXt::Thumb::MTime", mtime_str,
			       "tEXt::Software", "GNOME::ThumbnailFactory",
			       NULL);
  g_object_unref (pixbuf);
  if (saved_ok)
    {
      chmod (tmp_path, 0600);
      rename(tmp_path, path);

      pthread_mutex_lock (&priv->lock);
      
      g_hash_table_insert (factory->priv->failed_thumbs, digest, NULL);
      /* Make sure we don't re-read the directory. We should be uptodate
       * with all previous changes du to the ensure_uptodate above.
       * There is still a small window here where we might miss exisiting
       * thumbnails, but that shouldn't matter. (we would just redo them or
       * catch them later).
       */
      if (stat(dir, &statbuf) == 0)
	factory->priv->read_failed_mtime = statbuf.st_mtime;
      
      pthread_mutex_unlock (&priv->lock);
    }
  else
    {
      unlink (tmp_path);
      g_free (digest);
    }

  g_free (dir);
  g_free (path);
  g_free (tmp_path);
}

/**
 * gnome_thumbnail_md5:
 * @uri: an uri
 *
 * Calculates the MD5 checksum of the uri. This can be useful
 * if you want to manually handle thumbnail files.
 *
 * Return value: A string with the MD5 digest of the uri string.
 **/
char *
gnome_thumbnail_md5 (const char *uri)
{
  unsigned char digest[16];

  thumb_md5 (uri, digest);
  return thumb_digest_to_ascii (digest);
}

/**
 * gnome_thumbnail_path_for_uri:
 * @uri: an uri
 * @size: a thumbnail size
 *
 * Returns the filename that a thumbnail of size @size for @uri would have.
 *
 * Return value: an absolute filename
 **/
char *
gnome_thumbnail_path_for_uri (const char         *uri,
			      GnomeThumbnailSize  size)
{
  char *md5;
  char *file;
  char *path;

  md5 = gnome_thumbnail_md5 (uri);
  file = g_strconcat (md5, ".png", NULL);
  g_free (md5);
  
  path = g_build_filename (g_get_home_dir (),
			   ".thumbnails",
			   (size == GNOME_THUMBNAIL_SIZE_NORMAL)?"normal":"large",
			   file,
			   NULL);
    
  g_free (file);

  return path;
}

/**
 * gnome_thumbnail_has_uri:
 * @pixbuf: an loaded thumbnail pixbuf
 * @uri: a uri
 *
 * Returns whether the thumbnail has the correct uri embedded in the
 * Thumb::URI option in the png.
 *
 * Return value: TRUE if the thumbnail is for @uri
 **/
gboolean
gnome_thumbnail_has_uri (GdkPixbuf          *pixbuf,
			 const char         *uri)
{
  const char *thumb_uri;
  
  thumb_uri = gdk_pixbuf_get_option (pixbuf, "tEXt::Thumb::URI");
  if (!thumb_uri)
    return FALSE;

  return strcmp (uri, thumb_uri) == 0;
}

/**
 * gnome_thumbnail_is_valid:
 * @pixbuf: an loaded thumbnail #GdkPixbuf
 * @uri: a uri
 * @mtime: the mtime
 *
 * Returns whether the thumbnail has the correct uri and mtime embedded in the
 * png options.
 *
 * Return value: TRUE if the thumbnail has the right @uri and @mtime
 **/
gboolean
gnome_thumbnail_is_valid (GdkPixbuf          *pixbuf,
			  const char         *uri,
			  time_t              mtime)
{
  const char *thumb_uri, *thumb_mtime_str;
  time_t thumb_mtime;
  
  thumb_uri = gdk_pixbuf_get_option (pixbuf, "tEXt::Thumb::URI");
  if (!thumb_uri)
    return FALSE;
  if (strcmp (uri, thumb_uri) != 0)
    return FALSE;
  
  thumb_mtime_str = gdk_pixbuf_get_option (pixbuf, "tEXt::Thumb::MTime");
  if (!thumb_mtime_str)
    return FALSE;
  thumb_mtime = atol (thumb_mtime_str);
  if (mtime != thumb_mtime)
    return FALSE;
  
  return TRUE;
}
