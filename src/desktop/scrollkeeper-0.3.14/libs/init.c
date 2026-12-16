/* copyright (C) 2001 Sun Microsystems, Inc. */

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

#include <config.h>
#include <locale.h>
#include <sys/stat.h>
#include <glib/gi18n.h>
#include <libxml/parser.h>
#include <libxslt/xslt.h>
#include <scrollkeeper.h>

static xmlExternalEntityLoader network_loader;

void
sk_init (void)
{
	setlocale (LC_ALL, "");
	bindtextdomain (PACKAGE, sk_locale_dir);
	textdomain (PACKAGE);

	/* Every user reads the database. */
	umask (0022);

	network_loader = xmlGetExternalEntityLoader ();
	G_GNUC_BEGIN_IGNORE_DEPRECATIONS
	xmlSetExternalEntityLoader (xmlNoNetExternalEntityLoader);
	G_GNUC_END_IGNORE_DEPRECATIONS
}

void
sk_allow_network (void)
{
	xmlSetExternalEntityLoader (network_loader);
}

void
sk_cleanup (void)
{
	xsltCleanupGlobals ();
	xmlCleanupParser ();
}
