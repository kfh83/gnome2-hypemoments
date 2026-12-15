#include <config.h>

#include <bzlib.h>
#include <glib.h>
#include <glib/gstdio.h>
#include <stdio.h>
#include <string.h>
#include <zlib.h>

#include "yelp-io-channel.h"

static gchar *temp_dir = NULL;

static void
write_gz_file (const gchar *path, const gchar *data, gsize len)
{
	gzFile gz = gzopen (path, "wb");
	g_assert_nonnull (gz);
	g_assert_cmpint (gzwrite (gz, data, (unsigned int) len), ==, (int) len);
	g_assert_cmpint (gzclose (gz), ==, Z_OK);
}

static void
write_bz2_file (const gchar *path, const gchar *data, gsize len)
{
	BZFILE *bz = BZ2_bzopen (path, "wb");
	g_assert_nonnull (bz);
	g_assert_cmpint (BZ2_bzwrite (bz, (void *) data, (int) len), ==, (int) len);
	BZ2_bzclose (bz);
}

static void
test_plain_file (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "plain.txt", NULL);
	const gchar *payload = "Hello plain Yelp IO\nLine 2\n";
	GError *error = NULL;
	GIOChannel *chan;
	g_autofree gchar *contents = NULL;
	gsize len = 0;

	g_assert_true (g_file_set_contents (path, payload, -1, &error));
	g_assert_no_error (error);

	chan = yelp_io_channel_new_file (path, &error);
	g_assert_nonnull (chan);
	g_assert_no_error (error);
	g_assert_true (chan->is_readable);

	g_assert_cmpint (g_io_channel_read_to_end (chan, &contents, &len, &error),
			 ==, G_IO_STATUS_NORMAL);
	g_assert_no_error (error);
	g_assert_cmpuint (len, ==, strlen (payload));
	g_assert_cmpstr (contents, ==, payload);

	g_assert_cmpint (g_io_channel_shutdown (chan, FALSE, &error), ==, G_IO_STATUS_NORMAL);
	g_assert_no_error (error);
	g_io_channel_unref (chan);
}

static void
test_gz_file (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "sample.1.gz", NULL);
	const gchar *payload = ".TH SAMPLE 1\n.SH NAME\nsample \\- gzip test\n";
	GError *error = NULL;
	GIOChannel *chan;
	g_autofree gchar *contents = NULL;
	gsize len = 0;

	write_gz_file (path, payload, strlen (payload));

	chan = yelp_io_channel_new_file (path, &error);
	g_assert_nonnull (chan);
	g_assert_no_error (error);

	g_assert_cmpint (g_io_channel_read_to_end (chan, &contents, &len, &error),
			 ==, G_IO_STATUS_NORMAL);
	g_assert_no_error (error);
	g_assert_cmpstr (contents, ==, payload);

	g_assert_cmpint (g_io_channel_shutdown (chan, FALSE, &error), ==, G_IO_STATUS_NORMAL);
	g_io_channel_unref (chan);
}

static void
test_bz2_file (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "sample.1.bz2", NULL);
	const gchar *payload = ".TH SAMPLE 1\n.SH NAME\nsample \\- bzip2 test\n";
	GError *error = NULL;
	GIOChannel *chan;
	g_autofree gchar *contents = NULL;
	gsize len = 0;

	write_bz2_file (path, payload, strlen (payload));

	chan = yelp_io_channel_new_file (path, &error);
	g_assert_nonnull (chan);
	g_assert_no_error (error);

	g_assert_cmpint (g_io_channel_read_to_end (chan, &contents, &len, &error),
			 ==, G_IO_STATUS_NORMAL);
	g_assert_no_error (error);
	g_assert_cmpstr (contents, ==, payload);

	/* Calling shutdown followed by unref used to double-free BZFILE in yelp_io_free. */
	g_assert_cmpint (g_io_channel_shutdown (chan, FALSE, &error), ==, G_IO_STATUS_NORMAL);
	g_assert_no_error (error);
	g_io_channel_unref (chan);
}

static void
test_corrupt_bz2_read_error (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "corrupt.bz2", NULL);
	const gchar corrupt[] = "BZh91AY&SY\xff\xff\xff\xff\x00\x01\x02\x03";
	GError *error = NULL;
	GIOChannel *chan;
	gchar buf[64];
	gsize bytes_read = 12345;
	GIOStatus status;

	g_assert_true (g_file_set_contents (path, corrupt, (gssize) sizeof (corrupt) - 1, &error));
	g_assert_no_error (error);

	chan = yelp_io_channel_new_file (path, &error);
	g_assert_nonnull (chan);
	g_assert_no_error (error);

	g_assert_cmpint (g_io_channel_set_encoding (chan, NULL, &error), ==, G_IO_STATUS_NORMAL);
	g_io_channel_set_buffered (chan, FALSE);

	/* Previously, unsigned *bytes_read < 0 never triggered and BZ2_bzread returning -1 wrapped. */
	status = g_io_channel_read_chars (chan, buf, sizeof (buf), &bytes_read, &error);
	g_assert_cmpint (status, ==, G_IO_STATUS_ERROR);
	g_assert_cmpuint (bytes_read, ==, 0);
	g_assert_nonnull (error);
	g_clear_error (&error);

	g_io_channel_shutdown (chan, FALSE, NULL);
	g_io_channel_unref (chan);
}

static void
test_missing_file (void)
{
	g_autofree gchar *path = g_build_filename (temp_dir, "does-not-exist.bz2", NULL);
	GError *error = NULL;
	GIOChannel *chan;

	chan = yelp_io_channel_new_file (path, &error);
	g_assert_null (chan);
	g_assert_nonnull (error);
	g_clear_error (&error);
}

int
main (int argc, char **argv)
{
	g_autoptr (GError) error = NULL;
	int rc;

	g_test_init (&argc, &argv, NULL);
	temp_dir = g_dir_make_tmp ("yelp-io-test-XXXXXX", &error);
	g_assert_no_error (error);

	g_test_add_func ("/yelp/io/plain", test_plain_file);
	g_test_add_func ("/yelp/io/gz", test_gz_file);
	g_test_add_func ("/yelp/io/bz2", test_bz2_file);
	g_test_add_func ("/yelp/io/corrupt-bz2", test_corrupt_bz2_read_error);
	g_test_add_func ("/yelp/io/missing", test_missing_file);

	rc = g_test_run ();

	g_autofree gchar *p1 = g_build_filename (temp_dir, "plain.txt", NULL);
	g_autofree gchar *p2 = g_build_filename (temp_dir, "sample.1.gz", NULL);
	g_autofree gchar *p3 = g_build_filename (temp_dir, "sample.1.bz2", NULL);
	g_autofree gchar *p4 = g_build_filename (temp_dir, "corrupt.bz2", NULL);
	g_unlink (p1);
	g_unlink (p2);
	g_unlink (p3);
	g_unlink (p4);
	g_rmdir (temp_dir);
	g_free (temp_dir);

	return rc;
}
