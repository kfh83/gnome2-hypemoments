/* -*- mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

#include <stdlib.h>
#include <string.h>

#include <bonobo/bonobo-stream-client.h>
#include <bonobo/bonobo-stream-memory.h>
#include <bonobo/bonobo-exception.h>
#include <bonobo/bonobo-main.h>

#define BUFSIZE 100

static gboolean
test_read_write (BonoboStream *memstream)
{
	CORBA_Environment ev;
	char *write_string = "This is the BonoboStreamMem test application";
	char *read_string = 0;
	gboolean passed;
	Bonobo_Stream stream;

	stream = bonobo_object_corba_objref (BONOBO_OBJECT (memstream));
	
	CORBA_exception_init (&ev);
	printf ("\tWriting '%s' to stream\n", write_string);
	bonobo_stream_client_write_string (stream,
					   write_string, TRUE,
					   &ev);
	if (BONOBO_EX (&ev))
		printf ("\tWrite failed");
	CORBA_exception_free (&ev);

	CORBA_exception_init (&ev);
	Bonobo_Stream_seek (stream, 0, Bonobo_Stream_SeekSet, &ev);
	CORBA_exception_free (&ev);

	CORBA_exception_init (&ev);
	bonobo_stream_client_read_string (stream,
					  &read_string,
					  &ev);
	if (BONOBO_EX (&ev))
		printf ("\tRead failed");
	else
		printf ("\tRead '%s' from stream\n", read_string);
	CORBA_exception_free (&ev);

	passed = !strcmp (read_string, write_string);
	g_free (read_string);

	return passed;
}

/* Reading past the end returns no data, also when the stream can't grow. */
static void
test_read_past_end (void)
{
	CORBA_Environment ev;
	BonoboStream *memstream = bonobo_stream_mem_create ("0123456789", 10, TRUE, FALSE);
	Bonobo_Stream stream = bonobo_object_corba_objref (BONOBO_OBJECT (memstream));
	Bonobo_Stream_iobuf *buffer;

	CORBA_exception_init (&ev);
	Bonobo_Stream_seek (stream, 200, Bonobo_Stream_SeekSet, &ev);
	CORBA_exception_free (&ev);
	Bonobo_Stream_read (stream, 5, &buffer, &ev);
	g_assert (!BONOBO_EX (&ev));
	g_assert_cmpint (buffer->_length, ==, 0);
	CORBA_free (buffer);

	Bonobo_Stream_seek (stream, -1, Bonobo_Stream_SeekSet, &ev);
	g_assert (BONOBO_EX (&ev));
	CORBA_exception_free (&ev);
	bonobo_object_unref (memstream);
}

/* The caller doesn't have to ask for the length. */
static void
test_read_without_length (void)
{
	CORBA_Environment ev;
	BonoboStream *memstream = bonobo_stream_mem_create ("0123456789", 10, TRUE, FALSE);
	guint8 *data;

	CORBA_exception_init (&ev);
	data = bonobo_stream_client_read (bonobo_object_corba_objref (BONOBO_OBJECT (memstream)), 10, NULL, &ev);
	g_assert (!BONOBO_EX (&ev));
	g_assert_cmpmem (data, 10, "0123456789", 10);
	g_free (data);
	bonobo_object_unref (memstream);
}

int main (int argc, char *argv [])
{
	BonoboStream *memstream;
	guint8       *buffer;

	free (malloc (8));
	
	if (!bonobo_init (&argc, argv))
		g_error ("bonobo_init failed");
    
	printf ("Creating a stream in memory from scratch "
		"(size: %d bytes)\n", BUFSIZE);	
	memstream = bonobo_stream_mem_create (NULL,
					      BUFSIZE,
					      FALSE, TRUE);
	g_assert (test_read_write (memstream));
	bonobo_object_unref (memstream);


	printf ("Creating a stream in memory from pre-allocated buffer "
		"(size: %d bytes)\n", BUFSIZE);
	buffer = g_new0 (guint8, BUFSIZE);
	memstream = bonobo_stream_mem_create ((const char*) buffer,
					      BUFSIZE,
					      FALSE, TRUE);
	g_free (buffer);
	g_assert (test_read_write (memstream));
	bonobo_object_unref (memstream);

	test_read_past_end ();
	test_read_without_length ();

	return bonobo_debug_shutdown ();
}
