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
#include <glib/gi18n.h>
#include <libxml/parser.h>
#include <scrollkeeper.h>

gboolean
sk_update_url (const char *omf_name, const char *url, const char *new_omf_name)
{
	xmlDocPtr omf_doc = xmlReadFile (omf_name, NULL, 0);
	const xmlNode *root, *resource;
	xmlNodePtr identifier;
	gboolean updated = FALSE;

	if (omf_doc == NULL) {
		g_printerr (_("OMF file was not well-formed.\n"));
		return FALSE;
	}

	root = xmlDocGetRootElement (omf_doc);
	if (!sk_is_element (root, "omf"))
		g_printerr (_("Root element of OMF file is not <omf>.\n"));
	else if ((resource = sk_find_child (root, "resource")) == NULL)
		g_printerr (_("OMF file does not have <resource> element.\n"));
	else if ((identifier = sk_find_child (resource, "identifier")) != NULL) {
		xmlSetProp (identifier, (const xmlChar *) "url", (const xmlChar *) url);
		updated = xmlSaveFile (new_omf_name, omf_doc) >= 0;
	}

	xmlFreeDoc (omf_doc);
	return updated;
}
