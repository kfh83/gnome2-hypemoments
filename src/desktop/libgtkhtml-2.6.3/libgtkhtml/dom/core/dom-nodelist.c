/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/*
   Copyright (C) 2000 CodeFactory AB
   Copyright (C) 2000 Jonas Borgstr\366m <jonas@codefactory.se>
   Copyright (C) 2000 Anders Carlsson <andersca@codefactory.se>

   This library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Library General Public
   License as published by the Free Software Foundation; either
   version 2 of the License, or (at your option) any later version.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
   Library General Public License for more details.

   You should have received a copy of the GNU Library General Public License
   along with this library; see the file COPYING.LIB.  If not, write to
   the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.
*/

#include "dom-nodelist.h"

static GObjectClass *parent_class = NULL;

/**
 * dom_NodeList__get_length:
 * @list: a DomNodeList
 * 
 * Returns the number of nodes in the list. The range of valid child nodes is 0 to length-1.
 * 
 * Return value: The number of nodes in the list.
 **/
gulong
dom_NodeList__get_length (DomNodeList *list)
{
	return list->length (list);
}

/**
 * dom_NodeList__get_item:
 * @list: a DomNodeList
 * @index: Index into the node list.
 * 
 * Returns the indexth item in the collection or NULL if the index value specified is invalid.
 * 
 * Return value: The node at the indexth position in the node list.
 **/
DomNode *
dom_NodeList__get_item (DomNodeList *list, gulong index)
{
	return list->item (list, index);
}

static void
dom_node_list_finalize (GObject *object)
{
	DomNodeList *list = DOM_NODE_LIST (object);

	if (list->node)
		g_object_unref (list->node);
	
	if (list->str)
		g_free (list->str);

	parent_class->finalize (object);
}

static void
dom_node_list_class_init (DomNodeListClass *klass)
{
	GObjectClass *object_class = (GObjectClass *)klass;

	object_class->finalize = dom_node_list_finalize;

	parent_class = g_type_class_peek_parent (klass);
}

static void
dom_node_list_init (DomNodeList *list)
{
	list->node = NULL;
	list->str = NULL;
}

G_DEFINE_TYPE (DomNodeList, dom_node_list, G_TYPE_OBJECT)
