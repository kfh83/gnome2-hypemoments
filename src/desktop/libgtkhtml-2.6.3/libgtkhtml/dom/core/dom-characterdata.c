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

#include <string.h>

#include "dom/events/dom-event-utils.h"
#include "dom-characterdata.h"

/**
 * dom_CharacterData__get_data:
 * @cdata: a CharacterData
 * @exc: return value for an exception
 * 
 * Returns the character data of the node
 * 
 * Return value: the character data, this value must be freed.
 **/
DomString *
dom_CharacterData__get_data (DomCharacterData *cdata)
{
	return g_strdup ((const char *) DOM_NODE (cdata)->xmlnode->content);
}

/**
 * dom_CharacterData__set_data:
 * @cdata: a DomCharacterData
 * @data: The data to set.
 * @exc: Return location for an exception.
 * 
 * Sets the data for this CharacterData node
 **/
void
dom_CharacterData__set_data (DomCharacterData *cdata, const DomString *data, DomException *exc)
{
	gchar *oldValue = g_strdup ((const gchar *) DOM_NODE (cdata)->xmlnode->content);

	xmlNodeSetContent (DOM_NODE (cdata)->xmlnode, BAD_CAST data);

	/* Emit a mutation event */
	dom_MutationEvent_invoke (DOM_EVENT_TARGET (cdata), "DOMCharacterDataModified", TRUE, FALSE,
				  NULL, oldValue, (const gchar *) DOM_NODE (cdata)->xmlnode->content, NULL, 0);
	
	g_free (oldValue);
}

/**
 * dom_CharacterData__get_length: 
 * @cdata: a CharacterData
 * 
 * Returns the length of the character data of the node
 * 
 * Return value: the length of the character data
 **/
gulong
dom_CharacterData__get_length (DomCharacterData *cdata)
{
	return g_utf8_strlen ((const gchar *) DOM_NODE (cdata)->xmlnode->content, -1);
}

/* Finds the bytes of count characters from offset. A range that reaches past the end stops at the end, and an offset
 * past the end is an error, as DOM Level 2 specifies for CharacterData. */
static gboolean
find_range (gchar *buf, gulong offset, gulong count, gchar **start_buf, gchar **end_buf)
{
	gulong length = g_utf8_strlen (buf, -1);

	if (offset > length)
		return FALSE;

	*start_buf = g_utf8_offset_to_pointer (buf, offset);
	*end_buf = g_utf8_offset_to_pointer (*start_buf, MIN (count, length - offset));
	return TRUE;
}

/* Replaces the node's text with content and frees content. libxml2 frees the old text, which it may keep in the
 * document's dictionary. */
static void
set_content (DomCharacterData *cdata, gchar *content)
{
	xmlNodeSetContent (DOM_NODE (cdata)->xmlnode, BAD_CAST content);
	g_free (content);
}

/**
 * dom_CharacterData_replaceData:
 * @cdata: a DomCharacterData
 * @offset: The character offset at which to start replacing
 * @count: The number of characters to replace
 * @arg: The DomString which with the range must be replaced.
 * @exc: return value for an exception
 * 
 * Replace the characters starting at the specified offset with the specified string.
 **/
void
dom_CharacterData_replaceData (DomCharacterData *cdata, gulong offset, gulong count, DomString *arg, DomException *exc)
{
	gchar *buf = (gchar *) DOM_NODE (cdata)->xmlnode->content;
	gchar *start_buf, *end_buf;

	if (!find_range (buf, offset, count, &start_buf, &end_buf)) {
		DOM_SET_EXCEPTION (DOM_INDEX_SIZE_ERR);
		return;
	}

	set_content (cdata, g_strdup_printf ("%.*s%s%s", (int) (start_buf - buf), buf, arg, end_buf));
}

/**
 * dom_CharacterData_substringData: 
 * @cdata: a DomCharacterData
 * @offset: Start offset from substring to extract.
 * @count: The number of characters to extract
 * @exc: return value for an exception
 * 
 * Extracts a range of data from the node.
 * 
 * Return value: The specified substring. This value has to be freed.
 **/
DomString *
dom_CharacterData_substringData (DomCharacterData *cdata, gulong offset, gulong count, DomException *exc)
{
	gchar *start_buf, *end_buf;

	if (!find_range ((gchar *) DOM_NODE (cdata)->xmlnode->content, offset, count, &start_buf, &end_buf)) {
		DOM_SET_EXCEPTION (DOM_INDEX_SIZE_ERR);
		return NULL;
	}

	return g_strndup (start_buf, end_buf - start_buf);
}

/**
 * dom_CharacterData_appendData: 
 * @cdata: a DomCharacterData
 * @arg: the string to append
 * @exc: return value for an exception
 * 
 * Append the string to the end of the character data of the node.
 **/
void
dom_CharacterData_appendData (DomCharacterData *cdata, const DomString *arg, DomException *exc)
{
	xmlNodeAddContent (DOM_NODE (cdata)->xmlnode, BAD_CAST arg);
}

/**
 * dom_CharacterData_deleteData:
 * @cdata: a DomCharacterData
 * @offset: The offset from which to start removing.
 * @count: The number of units to delete.
 * @exc: Return value for an exception
 * 
 * Remove a range of characters from the specified node.
 **/
void
dom_CharacterData_deleteData (DomCharacterData *cdata, gulong offset, gulong count, DomException *exc)
{
	gchar *buf = (gchar *) DOM_NODE (cdata)->xmlnode->content;
	gchar *start_buf, *end_buf;

	if (!find_range (buf, offset, count, &start_buf, &end_buf)) {
		DOM_SET_EXCEPTION (DOM_INDEX_SIZE_ERR);
		return;
	}

	set_content (cdata, g_strdup_printf ("%.*s%s", (int) (start_buf - buf), buf, end_buf));
}

static void
dom_character_data_class_init (DomCharacterDataClass *klass)
{
}

static void
dom_character_data_init (DomCharacterData *doc)
{
}

G_DEFINE_TYPE (DomCharacterData, dom_character_data, DOM_TYPE_NODE)
