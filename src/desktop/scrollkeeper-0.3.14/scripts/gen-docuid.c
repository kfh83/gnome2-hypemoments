/* copyright (C) 2001 Sun Microsystems, Inc.*/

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
#include <uuid.h>
#include <scrollkeeper.h>

int
main (int argc, char **argv)
{
	char text[UUID_STR_LEN];
	uuid_t uuid;

	sk_init ();

	if (argc > 1) {
		gboolean help = strcmp (argv[1], "--help") == 0;

		if (help)
			g_print (_("Usage: %s\n"), argv[0]);
		else
			g_printerr (_("Usage: %s\n"), argv[0]);
		return help ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	uuid_generate_time (uuid);
	uuid_unparse (uuid, text);
	g_print ("%s\n", text);
	return EXIT_SUCCESS;
}
