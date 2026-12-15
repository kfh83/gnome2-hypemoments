#include <config.h>

#include <libgnomevfs/gnome-vfs.h>

#include "download.h"

#define BLOCK_SIZE 16384

struct Download {
	GnomeVFSAsyncHandle *handle;
	gboolean open;
	GString *contents;
	char block[BLOCK_SIZE];
	DownloadCallback callback;
	gpointer data;
};

static void read_block (Download *download);

static void
closed (GnomeVFSAsyncHandle *handle, GnomeVFSResult result, gpointer data)
{
}

static void
free_download (Download *download)
{
	if (download->open)
		gnome_vfs_async_close (download->handle, closed, NULL);
	g_string_free (download->contents, TRUE);
	g_free (download);
}

static void
finish (Download *download, GnomeVFSResult result)
{
	if (result == GNOME_VFS_OK)
		download->callback (download->contents->str, download->contents->len, NULL, download->data);
	else
		download->callback (NULL, 0, gnome_vfs_result_to_string (result), download->data);

	free_download (download);
}

static void
block_read (GnomeVFSAsyncHandle *handle, GnomeVFSResult result, gpointer buffer, GnomeVFSFileSize requested,
            GnomeVFSFileSize received, gpointer data)
{
	Download *download = data;

	if (result == GNOME_VFS_OK) {
		g_string_append_len (download->contents, download->block, (gssize) received);
		read_block (download);
	} else
		finish (download, result == GNOME_VFS_ERROR_EOF ? GNOME_VFS_OK : result);
}

static void
read_block (Download *download)
{
	gnome_vfs_async_read (download->handle, download->block, BLOCK_SIZE, block_read, download);
}

static void
opened (GnomeVFSAsyncHandle *handle, GnomeVFSResult result, gpointer data)
{
	Download *download = data;

	if (result != GNOME_VFS_OK) {
		finish (download, result);
		return;
	}

	download->open = TRUE;
	read_block (download);
}

Download *
download_start (const char *uri, DownloadCallback callback, gpointer data)
{
	Download *download = g_new0 (Download, 1);

	download->contents = g_string_new (NULL);
	download->callback = callback;
	download->data = data;
	gnome_vfs_async_open (&download->handle, uri, GNOME_VFS_OPEN_READ, GNOME_VFS_PRIORITY_DEFAULT, opened, download);
	return download;
}

void
download_cancel (Download *download)
{
	gnome_vfs_async_cancel (download->handle);
	free_download (download);
}
