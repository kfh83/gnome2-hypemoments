/* copyright (C) 2000 Sun Microsystems, Inc.*/

/*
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
 */

#include <config.h>
#include <stdlib.h>
#include <unistd.h>
#include <glib/gi18n.h>
#include <scrollkeeper.h>

static void G_GNUC_NORETURN
usage (void)
{
	g_printerr (_("Usage: scrollkeeper-preinstall [-n] <DOC FILE> <OMF FILE> <NEW OMF FILE>\n"));
	exit (EXIT_FAILURE);
}

int
main (int argc, char **argv)
{
	const char *document, *omf_name, *new_omf_name;
	char *url, *dir;
	gboolean updated;

	sk_init ();

	for (int option; (option = getopt (argc, argv, "n")) != -1; ) {
		if (option != 'n')
			usage ();
		sk_allow_network ();
	}
	if (argc - optind != 3)
		usage ();

	document = argv[optind];
	omf_name = argv[optind + 1];
	new_omf_name = argv[optind + 2];

	dir = g_path_get_dirname (new_omf_name);
	g_mkdir_with_parents (dir, 0755);
	g_free (dir);

	url = g_str_has_prefix (document, "file:") ? g_strdup (document) : g_strconcat ("file:", document, NULL);
	updated = sk_update_url (omf_name, url, new_omf_name);
	g_free (url);

	if (!updated) {
		char *contents;
		gsize length;

		g_printerr (_("Unable to update URL in OMF file %s.  Copying OMF file unchanged.\n"), omf_name);

		/* A missing file would break some packaging systems, which is worse than one document that isn't registered properly. */
		if (g_file_get_contents (omf_name, &contents, &length, NULL)) {
			g_file_set_contents (new_omf_name, contents, (gssize) length, NULL);
			g_free (contents);
		}
	}

	sk_cleanup ();
	return updated ? EXIT_SUCCESS : EXIT_FAILURE;
}
