/* copyright (C) 2001 Sun Microsystems */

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
#include <string.h>
#include <glib/gi18n.h>
#include <scrollkeeper.h>

int
main (int argc, char **argv)
{
	const char *extension;
	GArray *transforms;
	gboolean applied;

	sk_init ();

	if (argc < 4 || argc % 2 != 0) {
		g_printerr (_("Usage: scrollkeeper-extract <xml file> <stylesheet 1> <output file 1> <stylesheet 2> <output file 2> ...\n"));
		return EXIT_FAILURE;
	}

	extension = strrchr (argv[1], '.');
	if (extension == NULL || (strcmp (extension, ".sgml") != 0 && strcmp (extension, ".xml") != 0)) {
		g_printerr (_("Unrecognized file type: %s\n"), argv[1]);
		return EXIT_FAILURE;
	}

	transforms = g_array_new (FALSE, FALSE, sizeof (SkTransform));
	for (char **arg = argv + 2; *arg != NULL; arg += 2) {
		SkTransform transform = { arg[0], arg[1] };
		g_array_append_val (transforms, transform);
	}

	applied = sk_apply_stylesheets (argv[1], extension + 1, (const SkTransform *) (void *) transforms->data, transforms->len, SK_OUTPUT_DEFAULT);

	g_array_unref (transforms);
	sk_cleanup ();
	return applied ? EXIT_SUCCESS : EXIT_FAILURE;
}
