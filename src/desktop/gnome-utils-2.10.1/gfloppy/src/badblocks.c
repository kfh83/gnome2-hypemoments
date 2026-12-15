/*
 * badblocks.c		- Bad blocks checker
 *
 * Copyright (C) 1992, 1993, 1994  Remy Card <card@masi.ibp.fr>
 *                                 Laboratoire MASI, Institut Blaise Pascal
 *                                 Universite Pierre et Marie Curie (Paris VI)
 *
 * Copyright 1995, 1996, 1997 by Theodore Ts'o
 *
 * This file is based on the minix file system programs fsck and mkfs
 * written and copyrighted by Linus Torvalds <Linus.Torvalds@cs.helsinki.fi>
 * 
 * %Begin-Header%
 * This file may be redistributed under the terms of the GNU Public
 * License.
 * %End-Header%
 *
 */

/*
 * History:
 * 93/05/26	- Creation from e2fsck
 * 94/02/27	- Made a separate bad blocks checker
 * 99/09/30     - modified by Red Hat, Inc. (jrb@redhat.com) for use in gfloppy.
 */

#include "config.h"
#include <glib/gi18n.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/ioctl.h>

#ifdef HAVE_LINUX_FD_H
#include <linux/fd.h>
#include <linux/fs.h>
#endif

#include <et/com_err.h>
#include <ext2fs/ext2_io.h>

#include "fdformat.h"
#include "gfloppy.h"

int w_flag = 0;			/* do r/w test */
static unsigned long currently_testing = 0;
static unsigned long num_blocks = 0;
static GFloppy *internal_floppy = NULL;

static void
print_status (void)
{
	char *msg = NULL;
	gint val = 0;

	val = CLAMP ( (gint) ((0.67 +  0.33*((gfloat)currently_testing)/num_blocks) * 100), 67, 100);
	msg = g_strdup_printf ("%3d", val);
	fd_print (internal_floppy, MSG_PROGRESS, msg);
	g_free (msg);
}

static long do_test (int dev, char * buffer, int try, unsigned long block_size,
		     unsigned long current_block)
{
	long got;
	ext2_loff_t offset = (ext2_loff_t) current_block * (ext2_loff_t) block_size;

	/* Seek to the correct loc. */
	if (ext2fs_llseek (dev, offset, SEEK_SET) != offset)
		fd_print (internal_floppy, MSG_MESSAGE, _("Internal Error: Unable to seek to the correct location."));

	/* Try the read */
	got = read (dev, buffer, try * block_size);

	if (got < 0)
		got = 0;	
	if (got & 511) {
		char *msg;
		msg = g_strdup_printf (_("Internal Error: Weird value (%ld) in do_test\n"), got);
		fd_print (internal_floppy, MSG_MESSAGE, msg);
		g_free (msg);
	}
	got /= block_size;
	return got;
}

static void flush_bufs (int dev, int sync)
{
	if (sync && fsync (dev) == -1)
		;
		/*com_err (program_name, errno, "during fsync");*/

#ifdef BLKLSBUF
	ioctl (dev, BLKFLSBUF, 0);	/* In case this is a HD */
#endif
#ifdef FDFLUSH
	ioctl (dev, FDFLUSH, 0);	/* In case this is floppy */
#endif
}

static gint
test_ro (int dev, unsigned long blocks_count,
	 unsigned long block_size, 
	 unsigned long from_count)
{
#define TEST_BUFFER_BLOCKS 16
	char * blkbuf;
	int try;
	long got;

	blkbuf = g_malloc (TEST_BUFFER_BLOCKS * block_size);
	flush_bufs (dev, 0);
	try = TEST_BUFFER_BLOCKS;
	currently_testing = from_count;
	num_blocks = blocks_count;
	while (currently_testing < blocks_count)
	{
		char *msg;

		print_status ();
		if (currently_testing + try > blocks_count)
			try = blocks_count - currently_testing;
		got = do_test (dev, blkbuf, try, block_size, currently_testing);
		currently_testing += got;

		if (got == try) {
			try = TEST_BUFFER_BLOCKS;
			continue;
		} else {
			try = 1;
		}
	
		if (got == 0) {
			unsigned long *p;

			currently_testing++;

			/* We don't cast to a gpointer due to alignement purposes */
			p = g_malloc (sizeof (unsigned long));
			*p = currently_testing;

			internal_floppy->badblocks_list = g_list_append (internal_floppy->badblocks_list, (gpointer) p);

			msg = g_strdup_printf ("%lu", currently_testing);
			fd_print (internal_floppy, MSG_BADBLOCK, msg);
			g_free (msg);
			/*fprintf (out, "%lu\n", currently_testing++);*/
		}
		
	}
	num_blocks = 0;
/*	alarm(0); */
	fflush (stderr);
	g_free (blkbuf);

	return g_list_length (internal_floppy->badblocks_list);
}

gint
check_badblocks (GFloppy *floppy)
{
	unsigned long block_size;
	unsigned long blocks_count;
	unsigned long from_count;
	int dev;
	char *msg;

/*	while (!i)
	;*/
	fd_print (floppy, MSG_MESSAGE, _("Checking for bad blocks..."));
	internal_floppy = floppy;
	/* assume read-only test for now */
	w_flag = 0;

	/* setup defaults based on floppy */
	block_size = 512;
	blocks_count = floppy->nblocks;
	from_count = 0;

	dev = open (floppy->device, w_flag ? O_RDWR : O_RDONLY);
	if (dev < 0) {
		msg = g_strdup_printf (_("Failed to open device %s for badblock checking\n"),
			floppy->device);
		fd_print (floppy, MSG_MESSAGE, msg);
		g_free (msg);
		return -1;
	}


	internal_floppy->badblocks_list = NULL;
	test_ro (dev, blocks_count, block_size, from_count);

	close (dev);
	fd_print (floppy, MSG_MESSAGE, _("Checking for bad blocks... Done"));
	return 0;
}
