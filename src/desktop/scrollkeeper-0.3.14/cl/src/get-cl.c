/* copyright 2000, 2001 Sun Microsystems, Inc.
 * Copyright 2001, Red Hat, Inc., Ximian, Inc.
 * Copyright 2003, Malcolm Tredinnick.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

 * Some of this code (the temporary directory stuff) was originally copied from
 * ORBit2/linc2/src/linc-protocols.c and modified to fit into scrollkeeper. The
 * copyright attributions from that file have been added to this file.
 */

#include <config.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <glib/gi18n.h>
#include <glib/gstdio.h>
#include <scrollkeeper.h>

#define ORIGIN "scrollkeeper-get-cl"
#define TEMP_FILE_COUNT 5

/* Creates the user's own directory for temporary files. Anyone can create one in its place, so an existing one must belong to the
 * user and be closed to others. */
static char *
make_temp_dir (SkOutput output)
{
	char *name = g_strconcat ("scrollkeeper-", g_get_user_name (), NULL);
	char *path = g_build_filename (g_get_tmp_dir (), name, NULL);
	GStatBuf buf;

	g_free (name);
	if (g_mkdir (path, 0700) != 0 && errno != EEXIST) {
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("Unknown error on directory creation of %s (%s)\n"), path, g_strerror (errno));
		exit (EXIT_FAILURE);
	}

	if (g_lstat (path, &buf) != 0)
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("Cannot stat %s\n"), path);
	else if (buf.st_uid != getuid ())
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("Owner of %s is not the current user\n"), path);
	else if (!S_ISDIR (buf.st_mode) || (buf.st_mode & (S_IRWXG | S_IRWXO)) != 0)
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("Wrong permissions for %s\n"), path);
	else
		return path;

	exit (EXIT_FAILURE);
}

/* The first unused temporary file, or else the oldest one. Help browsers read the file later, so it can't be removed here. */
static char *
get_temp_file (const char *dir)
{
	char *oldest = NULL;
	gint64 oldest_time = G_MAXINT64;

	for (guint32 i = 0; i < TEMP_FILE_COUNT; i++) {
		char *name = g_strdup_printf ("contents.%" G_GUINT32_FORMAT, i);
		char *path = g_build_filename (dir, name, NULL);
		GStatBuf buf;
		gint64 time;

		g_free (name);
		time = g_lstat (path, &buf) == 0 ? (gint64) buf.st_mtime : -1;
		if (time < oldest_time) {
			oldest_time = time;
			g_free (oldest);
			oldest = path;
		}
		else
			g_free (path);

		if (time < 0)
			break;
	}

	g_unlink (oldest);
	return oldest;
}

int
main (int argc, char **argv)
{
	SkOutput output = SK_OUTPUT_DEFAULT;
	const char *locale, *basename;
	char *dir, *path;
	xmlDocPtr merged;
	gboolean saved;

	sk_init ();

	if (argc == 4 && strcmp (argv[1], "-v") == 0)
		output = SK_OUTPUT_VERBOSE;
	else if (argc != 3) {
		g_printerr (_("Usage: %s [-v] <LOCALE> <CATEGORY TREE FILE NAME>\n"), argv[0]);
		return EXIT_FAILURE;
	}
	locale = argv[argc - 2];
	basename = argv[argc - 1];

	merged = sk_merge_content_lists (sk_database_dir, locale, basename);
	if (merged == NULL) {
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("No Content List for this locale.\n"));
		return EXIT_FAILURE;
	}

	dir = make_temp_dir (output);
	path = get_temp_file (dir);
	saved = xmlSaveFile (path, merged) >= 0;
	if (saved)
		g_print ("%s\n", path);
	else
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("[!] Cannot write the temporary file %s\n"), path);

	g_free (path);
	g_free (dir);
	xmlFreeDoc (merged);
	sk_cleanup ();
	return saved ? EXIT_SUCCESS : EXIT_FAILURE;
}
