/* Checks that a cached stream gives the same results as the stream below it. */
#include <string.h>

#include <libbonobo.h>

#include "monikers/bonobo-stream-cache.h"

/* More than one page of the cache. */
#define DATA_SIZE 20000

static void
check_contents (Bonobo_Stream stream, const guint8 *expected, guint size)
{
	CORBA_Environment ev;
	Bonobo_Stream_iobuf *buffer;

	CORBA_exception_init (&ev);
	Bonobo_Stream_seek (stream, 0, Bonobo_Stream_SeekSet, &ev);
	g_assert (!BONOBO_EX (&ev));
	Bonobo_Stream_read (stream, 2 * DATA_SIZE, &buffer, &ev);
	g_assert (!BONOBO_EX (&ev));
	g_assert_cmpmem (buffer->_buffer, buffer->_length, expected, size);
	CORBA_free (buffer);
}

int
main (int argc, char *argv [])
{
	CORBA_Environment ev;
	BonoboObject *memory, *cache;
	Bonobo_Stream below, stream;
	guint8 *data;
	guint i;

	if (!bonobo_init (&argc, argv))
		g_error ("Can not bonobo_init");

	CORBA_exception_init (&ev);
	memory = BONOBO_OBJECT (bonobo_stream_mem_create (NULL, 0, FALSE, TRUE));
	below = BONOBO_OBJREF (memory);
	cache = bonobo_stream_cache_create (below, &ev);
	g_assert (!BONOBO_EX (&ev));
	stream = BONOBO_OBJREF (cache);

	data = g_malloc (DATA_SIZE);
	for (i = 0; i < DATA_SIZE; i++)
		data [i] = i % 251;

	/* A write that starts inside a page and covers several. */
	bonobo_stream_client_write (stream, data, 100, &ev);
	bonobo_stream_client_write (stream, data + 100, DATA_SIZE - 100, &ev);
	g_assert (!BONOBO_EX (&ev));
	check_contents (stream, data, DATA_SIZE);
	Bonobo_Stream_commit (stream, &ev);
	CORBA_exception_free (&ev);	/* The memory stream has no commit. */
	check_contents (below, data, DATA_SIZE);

	/* A relative seek starts from the position in the cached stream. */
	Bonobo_Stream_seek (stream, 10, Bonobo_Stream_SeekSet, &ev);
	bonobo_stream_client_write (stream, "abc", 3, &ev);
	g_assert_cmpint (Bonobo_Stream_seek (stream, 5, Bonobo_Stream_SeekCur, &ev), ==, 18);
	bonobo_stream_client_write (stream, "def", 3, &ev);
	g_assert (!BONOBO_EX (&ev));
	memcpy (data + 10, "abc", 3);
	memcpy (data + 18, "def", 3);

	/* Truncating keeps the written data before the new end. */
	Bonobo_Stream_truncate (stream, 50, &ev);
	g_assert (!BONOBO_EX (&ev));
	check_contents (stream, data, 50);
	check_contents (below, data, 50);

	/* The end of the stream includes data that is only in the cache. */
	bonobo_stream_client_write (stream, data + 50, 25, &ev);
	g_assert_cmpint (Bonobo_Stream_seek (stream, 0, Bonobo_Stream_SeekEnd, &ev), ==, 75);

	g_free (data);
	bonobo_object_unref (cache);
	bonobo_object_unref (memory);

	return bonobo_debug_shutdown ();
}
