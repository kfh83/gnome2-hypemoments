/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
 * Copyright (C) 2000-2001 CodeFactory AB
 * Copyright (C) 2000-2001 Anders Carlsson <andersca@codefactory.se>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#include <string.h>
#include "dom-text.h"

/**
 * dom_Text_splitText:
 * @text: a DomText
 * @offset: The offset at which to split, starting from 0.
 * @exc: Return location for an exception.
 * 
 * Breaks this node into two nodes at the specified offset, keeping both in the tree as siblings.
 * 
 * Return value: The newly created text node.
 **/
DomText *
dom_Text_splitText (DomText *text, gulong offset, DomException *exc)
{
	gulong datalength = g_utf8_strlen ((const gchar *) DOM_NODE (text)->xmlnode->content, -1);
	DomString *substring;
	DomNode *new_node;
	xmlNode *node;
	
	if (offset > datalength) {
		DOM_SET_EXCEPTION (DOM_INDEX_SIZE_ERR);
		return NULL;
	}

	/* First, substring the data from offset to the end of the string */
	substring = dom_CharacterData_substringData (DOM_CHARACTER_DATA (text), offset, datalength - offset, NULL);

	/* Then delete it from this node, which keeps the data before offset */
	dom_CharacterData_deleteData (DOM_CHARACTER_DATA (text), offset, datalength - offset, NULL);

	/* Create the new node */
	new_node = dom_Node_mkref (xmlNewDocTextLen (DOM_NODE (text)->xmlnode->doc, BAD_CAST substring, strlen (substring)));
	g_free (substring);

	/* And link it in after this node. xmlAddNextSibling would merge the two text nodes back into one and free the new one. */
	node = DOM_NODE (text)->xmlnode;
	new_node->xmlnode->parent = node->parent;
	new_node->xmlnode->prev = node;
	new_node->xmlnode->next = node->next;
	if (node->next)
		node->next->prev = new_node->xmlnode;
	else if (node->parent)
		node->parent->last = new_node->xmlnode;
	node->next = new_node->xmlnode;

	/* Finally, return the new text node */
	return DOM_TEXT (new_node);
}

static void
dom_text_class_init (DomTextClass *klass)
{
}

static void
dom_text_init (DomText *doc)
{
}

G_DEFINE_TYPE (DomText, dom_text, DOM_TYPE_CHARACTER_DATA)
