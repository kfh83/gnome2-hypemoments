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

#define ORIGIN "scrollkeeper-install"

static void G_GNUC_NORETURN
usage (void)
{
	g_printerr (_("Usage: scrollkeeper-install [-n] [-v] [-q] [-p <SCROLLKEEPER_DB_DIR>] <OMF FILE>\n"));
	exit (EXIT_FAILURE);
}

int
main (int argc, char **argv)
{
	const char *database_dir = sk_database_dir;
	char *omf_name;
	SkOutput output = SK_OUTPUT_DEFAULT;
	gboolean installed;

	sk_init ();

	for (int option; (option = getopt (argc, argv, "p:vqn")) != -1; ) {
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
		case 'n':
			sk_allow_network ();
			break;
		default:
			usage ();
		}
	}
	if (argc - optind != 1)
		usage ();
	omf_name = g_canonicalize_filename (argv[optind], NULL);

	if (!sk_database_create (database_dir, output)) {
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("Could not create database.  Aborting install.\n"));
		return EXIT_FAILURE;
	}

	sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("Registering %s\n"), omf_name);
	installed = sk_install (omf_name, database_dir, output);
	if (!installed)
		sk_message (output, SK_OUTPUT_DEFAULT, ORIGIN, _("Unable to register %s\n"), omf_name);

	g_free (omf_name);
	sk_cleanup ();
	return installed ? EXIT_SUCCESS : EXIT_FAILURE;
}
