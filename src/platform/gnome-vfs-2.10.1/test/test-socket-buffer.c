/* Buffered reads from a socket that is made of functions in this file. */
#include <string.h>

#include <libgnomevfs/gnome-vfs-socket-buffer.h>

static const char stream[] = "first\r\nsecond";

static GnomeVFSResult
stream_read (gpointer connection, gpointer buffer, GnomeVFSFileSize bytes,
	     GnomeVFSFileSize *bytes_read, GnomeVFSCancellation *cancellation)
{
	gsize *position = connection;

	/* Two bytes at a time, so that the boundary is split over two reads */
	*bytes_read = MIN (MIN (bytes, 2), strlen (stream) - *position);
	if (*bytes_read == 0)
		return GNOME_VFS_ERROR_EOF;
	memcpy (buffer, stream + *position, *bytes_read);
	*position += *bytes_read;
	return GNOME_VFS_OK;
}

static void
stream_close (gpointer connection, GnomeVFSCancellation *cancellation)
{
}

static GnomeVFSSocketImpl stream_impl = { stream_read, NULL, stream_close, NULL };

static void
test_read_until (void)
{
	gsize position = 0;
	GnomeVFSSocketBuffer *buffer = gnome_vfs_socket_buffer_new (gnome_vfs_socket_new (&stream_impl, &position));
	GnomeVFSFileSize bytes_read;
	gboolean found = FALSE;
	GString *line = g_string_new (NULL);
	char data[32];

	while (!found) {
		g_assert_cmpint (gnome_vfs_socket_buffer_read_until (buffer, data, sizeof data, "\r\n", 2,
								     &bytes_read, &found, NULL),
				 ==, GNOME_VFS_OK);
		g_string_append_len (line, data, bytes_read);
	}
	g_assert_cmpstr (line->str, ==, "first\r\n");
	g_string_free (line, TRUE);
	gnome_vfs_socket_buffer_destroy (buffer, TRUE, NULL);
}

static void
test_empty_read (void)
{
	gsize position = 0;
	GnomeVFSSocketBuffer *buffer = gnome_vfs_socket_buffer_new (gnome_vfs_socket_new (&stream_impl, &position));
	GnomeVFSFileSize bytes_read = 1;
	char data[1];

	g_assert_cmpint (gnome_vfs_socket_buffer_read (buffer, data, 0, &bytes_read, NULL), ==, GNOME_VFS_OK);
	g_assert_cmpuint (bytes_read, ==, 0);
	/* The count is optional. */
	g_assert_cmpint (gnome_vfs_socket_buffer_read (buffer, data, 0, NULL, NULL), ==, GNOME_VFS_OK);
	gnome_vfs_socket_buffer_destroy (buffer, TRUE, NULL);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/socket-buffer/read-until", test_read_until);
	g_test_add_func ("/socket-buffer/empty-read", test_empty_read);
	return g_test_run ();
}
