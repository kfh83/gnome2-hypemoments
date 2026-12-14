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
	g_printerr (_("Usage: scrollkeeper-uninstall [-v] [-q] [-p <SCROLLKEEPER_DB_DIR>] <OMF FILE>\n"));
	exit (EXIT_FAILURE);
}

int
main (int argc, char **argv)
{
	const char *database_dir = sk_database_dir;
	SkOutput output = SK_OUTPUT_DEFAULT;
	char *omf_name;

	sk_init ();

	for (int option; (option = getopt (argc, argv, "p:vq")) != -1; ) {
		switch (option) {
		case 'p':
			database_dir = optarg;
			break;
		case 'v':
			output = SK_OUTPUT_VERBOSE;
			break;
		case 'q':
			output = SK_OUTPUT_QUIET;
			break;
		default:
			usage ();
		}
	}
	if (argc - optind != 1)
		usage ();

	omf_name = g_canonicalize_filename (argv[optind], NULL);
	sk_message (output, SK_OUTPUT_DEFAULT, "scrollkeeper-uninstall", _("Unregistering %s\n"), omf_name);
	sk_uninstall (omf_name, database_dir, output);

	g_free (omf_name);
	sk_cleanup ();
	return EXIT_SUCCESS;
}
