/*
 * sj-metadata-musicbrainz.c
 * Copyright (C) 2003 Ross Burton <ross@burtonini.com>
 *
 * Linux CD-ROM TOC reader (and optional MusicBrainz 5 lookup).
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 */

#include "sound-juicer.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#ifdef __linux__
#include <linux/cdrom.h>
#endif

#include <glib.h>
#include <glib/gi18n.h>
#include <glib-object.h>
#include <nautilus-burn-drive.h>

#include "sj-metadata-musicbrainz.h"
#include "sj-structures.h"
#include "sj-error.h"
#include "sj-genres.h"

struct SjMetadataMusicbrainzPrivate {
  GError *construct_error;
  char *http_proxy;
  int http_proxy_port;
  char *cdrom;
  GList *albums;
  GError *error;
};

static GError *mb_get_new_error (SjMetadata *metadata);
static void mb_set_cdrom (SjMetadata *metadata, const char *device);
static void mb_set_proxy (SjMetadata *metadata, const char *proxy);
static void mb_set_proxy_port (SjMetadata *metadata, const int port);
static void mb_list_albums (SjMetadata *metadata, GError **error);

static GObjectClass *parent_class = NULL;

static void
sj_metadata_musicbrainz_finalize (GObject *object)
{
  SjMetadataMusicbrainzPrivate *priv;
  g_return_if_fail (object != NULL);
  priv = SJ_METADATA_MUSICBRAINZ (object)->priv;

  g_clear_error (&priv->construct_error);
  g_free (priv->http_proxy);
  g_free (priv->cdrom);
  g_free (priv);

  G_OBJECT_CLASS (parent_class)->finalize (object);
}

static void
sj_metadata_musicbrainz_instance_init (GTypeInstance *instance, gpointer g_class)
{
  SjMetadataMusicbrainz *self = (SjMetadataMusicbrainz *) instance;
  self->priv = g_new0 (SjMetadataMusicbrainzPrivate, 1);
}

static void
metadata_interface_init (gpointer g_iface, gpointer iface_data)
{
  SjMetadataClass *klass = (SjMetadataClass *) g_iface;
  klass->get_new_error = mb_get_new_error;
  klass->set_cdrom = mb_set_cdrom;
  klass->set_proxy = mb_set_proxy;
  klass->set_proxy_port = mb_set_proxy_port;
  klass->list_albums = mb_list_albums;
}

static void
sj_metadata_musicbrainz_class_init (gpointer g_class, gpointer class_data)
{
  GObjectClass *object_class = G_OBJECT_CLASS (g_class);
  parent_class = g_type_class_peek_parent (g_class);
  object_class->finalize = sj_metadata_musicbrainz_finalize;
}

GType
sj_metadata_musicbrainz_get_type (void)
{
  static gsize type = 0;
  if (g_once_init_enter (&type)) {
    static const GTypeInfo info = {
      sizeof (SjMetadataMusicbrainzClass),
      NULL,
      NULL,
      sj_metadata_musicbrainz_class_init,
      NULL,
      NULL,
      sizeof (SjMetadataMusicbrainz),
      0,
      sj_metadata_musicbrainz_instance_init,
      NULL
    };
    static const GInterfaceInfo metadata_i_info = {
      metadata_interface_init,
      NULL, NULL
    };
    GType t = g_type_register_static (G_TYPE_OBJECT, "SjMetadataMusicBrainzClass", &info, 0);
    g_type_add_interface_static (t, SJ_TYPE_METADATA, &metadata_i_info);
    g_once_init_leave (&type, t);
  }
  return (GType) type;
}

GObject *
sj_metadata_musicbrainz_new (void)
{
  return g_object_new (sj_metadata_musicbrainz_get_type (), NULL);
}

static GList *
read_cd_toc (const char *device, GError **error)
{
#ifdef __linux__
  int fd;
  struct cdrom_tochdr tochdr;
  AlbumDetails *album;
  int first_track, last_track, i;
  int *lba;
  int n_entries;

  fd = open (device, O_RDONLY | O_NONBLOCK);
  if (fd < 0) {
    g_set_error (error, SJ_ERROR, SJ_ERROR_CD_LOOKUP_ERROR,
                 _("Cannot read CD: %s"), g_strerror (errno));
    return NULL;
  }

  if (ioctl (fd, CDROMREADTOCHDR, &tochdr) < 0) {
    int err = errno;
    close (fd);
    g_set_error (error, SJ_ERROR, SJ_ERROR_CD_LOOKUP_ERROR,
                 _("Cannot read CD: %s"), g_strerror (err));
    return NULL;
  }

  first_track = tochdr.cdth_trk0;
  last_track = tochdr.cdth_trk1;
  if (first_track < 1 || last_track < first_track) {
    close (fd);
    return NULL;
  }

  n_entries = (last_track - first_track + 1) + 1; /* +1 for leadout */
  lba = g_new0 (int, n_entries);

  for (i = first_track; i <= last_track; i++) {
    struct cdrom_tocentry entry;
    memset (&entry, 0, sizeof (entry));
    entry.cdte_track = (unsigned char) i;
    entry.cdte_format = CDROM_LBA;
    if (ioctl (fd, CDROMREADTOCENTRY, &entry) == 0)
      lba[i - first_track] = entry.cdte_addr.lba;
  }

  {
    struct cdrom_tocentry leadout;
    memset (&leadout, 0, sizeof (leadout));
    leadout.cdte_track = CDROM_LEADOUT;
    leadout.cdte_format = CDROM_LBA;
    if (ioctl (fd, CDROMREADTOCENTRY, &leadout) == 0)
      lba[n_entries - 1] = leadout.cdte_addr.lba;
  }
  close (fd);

  album = g_new0 (AlbumDetails, 1);
  album->artist = g_strdup (_("Unknown Artist"));
  album->title = g_strdup (_("Unknown Title"));

  for (i = first_track; i <= last_track; i++) {
    TrackDetails *track = g_new0 (TrackDetails, 1);
    int sectors = lba[i - first_track + 1] - lba[i - first_track];
    if (sectors < 0)
      sectors = 0;

    track->album = album;
    track->number = i;
    track->title = g_strdup_printf (_("Track %d"), i);
    track->artist = g_strdup (album->artist);
    track->duration = sectors / 75;
    track->genre = LAST_GENRE;
    album->tracks = g_list_append (album->tracks, track);
    album->number++;
  }

  g_free (lba);
  return g_list_append (NULL, album);
#else
  g_set_error (error, SJ_ERROR, SJ_ERROR_CD_LOOKUP_ERROR,
               _("Cannot read CD on this platform"));
  return NULL;
#endif
}

static gboolean
fire_signal_idle (gpointer data)
{
  SjMetadataMusicbrainz *m = SJ_METADATA_MUSICBRAINZ (data);
  g_signal_emit_by_name (G_OBJECT (m), "metadata", m->priv->albums, m->priv->error);
  return FALSE;
}

static GError *
mb_get_new_error (SjMetadata *metadata)
{
  GError *error = NULL;
  if (metadata == NULL || SJ_METADATA_MUSICBRAINZ (metadata)->priv == NULL) {
    g_set_error (&error,
                 SJ_ERROR, SJ_ERROR_INTERNAL_ERROR,
                 _("MusicBrainz metadata object is not valid. This is bad, check your console for errors."));
    return error;
  }
  return SJ_METADATA_MUSICBRAINZ (metadata)->priv->construct_error;
}

static void
mb_set_cdrom (SjMetadata *metadata, const char *device)
{
  SjMetadataMusicbrainzPrivate *priv;
  g_return_if_fail (metadata != NULL);
  g_return_if_fail (device != NULL);
  priv = SJ_METADATA_MUSICBRAINZ (metadata)->priv;

  g_free (priv->cdrom);
  priv->cdrom = g_strdup (device);
}

static void
mb_set_proxy (SjMetadata *metadata, const char *proxy)
{
  SjMetadataMusicbrainzPrivate *priv;
  g_return_if_fail (metadata != NULL);
  priv = SJ_METADATA_MUSICBRAINZ (metadata)->priv;

  g_free (priv->http_proxy);
  priv->http_proxy = g_strdup (proxy ? proxy : "");
}

static void
mb_set_proxy_port (SjMetadata *metadata, const int port)
{
  SjMetadataMusicbrainzPrivate *priv;
  g_return_if_fail (metadata != NULL);
  priv = SJ_METADATA_MUSICBRAINZ (metadata)->priv;

  priv->http_proxy_port = port;
}

static gpointer
lookup_cd (gpointer data)
{
  SjMetadata *metadata = SJ_METADATA (data);
  SjMetadataMusicbrainzPrivate *priv;
  NautilusBurnMediaType type;

  g_return_val_if_fail (SJ_IS_METADATA_MUSICBRAINZ (metadata), NULL);
  priv = SJ_METADATA_MUSICBRAINZ (metadata)->priv;
  g_return_val_if_fail (priv->cdrom != NULL, NULL);
  priv->error = NULL;

  type = nautilus_burn_drive_get_media_type_from_path (priv->cdrom);
  if (type == NAUTILUS_BURN_MEDIA_TYPE_ERROR) {
    char *msg;
    SjError err;

    if (access (priv->cdrom, R_OK) == 0) {
      msg = g_strdup_printf (_("Device '%s' does not contain a media"), priv->cdrom);
      err = SJ_ERROR_CD_NO_MEDIA;
    } else {
      msg = g_strdup_printf (_("Device '%s' could not be opened. Check the access permissions on the device."), priv->cdrom);
      err = SJ_ERROR_CD_PERMISSION_ERROR;
    }
    priv->error = g_error_new (SJ_ERROR, err, _("Cannot read CD: %s"), msg);
    g_free (msg);

    priv->albums = NULL;
    g_idle_add (fire_signal_idle, metadata);
    return NULL;
  }

  priv->albums = read_cd_toc (priv->cdrom, &priv->error);
  g_idle_add (fire_signal_idle, metadata);
  return priv->albums;
}

static void
mb_list_albums (SjMetadata *metadata, GError **error)
{
  GThread *thread;

  thread = g_thread_try_new ("sj-cd-lookup", lookup_cd, metadata, error);
  if (thread != NULL)
    g_thread_unref (thread);
}
