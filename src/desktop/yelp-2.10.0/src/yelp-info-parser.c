/*
 * Copyright (C) 2005 Davyd Madeley  <davyd@madeley.id.au>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 *
 * Author: Davyd Madeley  <davyd@madeley.id.au>
 */

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <glib.h>
#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

#include "yelp-io-channel.h"
#include "yelp-info-parser.h"
#include "yelp-utils.h"

#ifdef YELP_DEBUG
#define d(x) x
#else
#define d(x)
#endif

/* Part 1: Parse File Into Tree Store */

enum
{
	PAGE_TAG_TABLE,
	PAGE_NODE,
	PAGE_INDIRECT,
	PAGE_OTHER
};

enum
{
	COLUMN_PAGE_NO,
	COLUMN_PAGE_NAME,
	COLUMN_PAGE_CONTENT,
	
	N_COLUMNS
};

static int
page_type (const char *page)
{
	if (strncmp (page, "Tag Table:\n", 11) == 0)
		return PAGE_TAG_TABLE;
	else if (strncmp (page, "Indirect:\n", 10) == 0)
		return PAGE_INDIRECT;
	else if (strncmp (page, "File: ", 6) == 0)
		return PAGE_NODE;
	else
		return PAGE_OTHER;
}

static char *
open_info_file (const char *file)
{
	GIOChannel *channel;
	gsize i;
	gsize len = 0;
	char *str = NULL;
	GIOStatus status;

	d (g_print ("!! Opening %s...\n", file));
	
	channel = yelp_io_channel_new_file (file, NULL);
	if (!channel)
		return NULL;

	status = g_io_channel_read_to_end (channel, &str, &len, NULL);
	g_io_channel_shutdown (channel, FALSE, NULL);
	g_io_channel_unref (channel);

	if (status != G_IO_STATUS_NORMAL || !str) {
		g_free (str);
		return NULL;
	}

	for (i = 0; i + 1 < len; i++)
	{
		if (str[i] == '\0' && str[i+1] == '\b')
		{
			d (g_print ("=> got a NULL, replacing\n"));
			str[i] = ' ';
			str[i+1] = ' ';
		}
	}

	return str;
}

static char *
find_indirect_file (const char *base_dir, const char *name)
{
	static const char * const exts[] = { "", ".gz", ".bz2", NULL };
	const char *dirs[3];
	int d_idx = 0;
	int i, j;

	if (base_dir && *base_dir != '\0')
		dirs[d_idx++] = base_dir;
	dirs[d_idx++] = "/usr/share/info";
	dirs[d_idx] = NULL;

	for (i = 0; dirs[i] != NULL; i++) {
		for (j = 0; exts[j] != NULL; j++) {
			char *candidate = g_strdup_printf ("%s/%s%s",
							   dirs[i], name, exts[j]);
			if (g_file_test (candidate, G_FILE_TEST_IS_REGULAR))
				return candidate;
			g_free (candidate);
		}
	}

	return NULL;
}

static char *
process_indirect_map (const char *page, const char *base_dir)
{
	char **lines;
	char **ptr;
	char *composite = NULL;
	gsize comp_len = 0;
	
	lines = g_strsplit (page, "\n", 0);

	for (ptr = lines + 1; *ptr != NULL; ptr++);
	for (ptr--; ptr != lines; ptr--)
	{
		char **items;
		char *filename;
		char *str;
		char **pages;
		int offset;
		gsize plength;

		d (g_print ("Line: %s\n", *ptr));
		items = g_strsplit (*ptr, ": ", 2);

		if (items[0] && items[1])
		{
			filename = find_indirect_file (base_dir, items[0]);
			str = filename ? open_info_file (filename) : NULL;

			if (str) {
				pages = g_strsplit (str, "\x1f", 2);
				g_free (str);

				offset = atoi (items[1]);
				if (offset >= 0 && pages && pages[0] && pages[1]) {
					gsize needed;

					plength = strlen (pages[1]);
					needed = (gsize) offset + 1 + plength;

					d (g_print ("Need to make string %s+%zu bytes = %zu\n",
						    items[1], plength, needed));

					if (!composite) {
						comp_len = needed;
						composite = g_malloc (comp_len + 1);
						memset (composite, '-', comp_len);
						composite[comp_len] = '\0';
					} else if (needed > comp_len) {
						composite = g_realloc (composite, needed + 1);
						memset (composite + comp_len, '-', needed - comp_len);
						comp_len = needed;
						composite[comp_len] = '\0';
					}

					composite[offset] = '\x1f';
					memcpy (composite + offset + 1, pages[1], plength);
				}
				g_strfreev (pages);
			}
			g_free (filename);
		}
		
		g_strfreev (items);
	}

	g_strfreev (lines);

	return composite;
}

static GHashTable *
process_tag_table (const char *page)
{
	/* Let's assume we've been passed a valid page */

	GHashTable *table;
	char **lines;
	char **ptr;
	char **items;

	table = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);
	lines = g_strsplit (page, "\n", 0);

	for (ptr = lines; *ptr != NULL; ptr++)
	{
		if (strncmp (*ptr, "Node: ", 6) == 0)
		{
			items = g_strsplit (*ptr, "\x7f", 2);
			if (items[0] && items[1]) {
				d (g_print ("Node: %s Offset: %s\n",
					    items[0] + 6, items[1]));
				g_hash_table_insert (table,
						     g_strdup (items[0] + 6),
						     g_strdup (items[1]));
			}
			g_strfreev (items);
		}
	}

	g_strfreev (lines);

	return table;
}

static char *
get_value_after (const char *source, const char *required)
{
	char *ret, *ret_cp;
	char *source_cp;
	char *ptr;

	if (!source)
		return NULL;

	source_cp = g_strdup (source);
	
	ptr = g_strstr_len (source_cp, strlen (source_cp), required);
	if (!ptr) {
		g_free (source_cp);
		return NULL;
	}
	ret = ptr + strlen (required);
	ptr = g_strstr_len (ret, strlen (ret), ",");
	/* if there is no pointer, we're at the end of the string */
	if (ptr)
		ret_cp = g_strndup (ret, (gsize) (ptr - ret));
	else
		ret_cp = g_strdup (ret);

	g_free (source_cp);

	return ret_cp;
}

static int
node2page (GHashTable *nodes2offsets, GHashTable *offsets2pages, const char *node)
{
	char *offset;
	gpointer val = NULL;

	if (!nodes2offsets || !offsets2pages || !node)
		return -1;

	offset = g_hash_table_lookup (nodes2offsets, node);
	if (!offset)
		return -1;

	if (!g_hash_table_lookup_extended (offsets2pages, offset, NULL, &val))
		return -1;

	return GPOINTER_TO_INT (val);
}

static GtkTreeIter *
node2iter (GHashTable *nodes2iters, const char *node)
{
	GtkTreeIter *iter;

	if (!nodes2iters || !node)
		return NULL;
	
	iter = g_hash_table_lookup (nodes2iters, node);
	if (!iter)
		d (g_print ("Could not retrieve iter for node %s\n", node));
	return iter;
}

static gboolean
iter_has_parent (GtkTreeStore *tree, GtkTreeIter *child, GtkTreeIter *expected_parent)
{
	GtkTreeIter actual_parent;
	gboolean has_parent;
	GtkTreePath *p1, *p2;
	gboolean same;

	if (!child)
		return FALSE;

	has_parent = gtk_tree_model_iter_parent (GTK_TREE_MODEL (tree),
						 &actual_parent, child);
	if (!expected_parent)
		return !has_parent;
	if (!has_parent)
		return FALSE;

	p1 = gtk_tree_model_get_path (GTK_TREE_MODEL (tree), &actual_parent);
	p2 = gtk_tree_model_get_path (GTK_TREE_MODEL (tree), expected_parent);
	same = (gtk_tree_path_compare (p1, p2) == 0);
	gtk_tree_path_free (p1);
	gtk_tree_path_free (p2);
	return same;
}

static void
process_page (GtkTreeStore *tree, GHashTable *nodes2offsets,
	      GHashTable *offsets2pages, GHashTable *nodes2iters,
	      int *processed_table, int num_pages,
	      char **page_list, const char *page_text)
{
	GtkTreeIter *iter;
	GtkTreeIter *up_iter;
	GtkTreeIter *prev_iter;
	
	char **parts;
	char *node;
	char *up;
	char *prev;
	char *next;
	char *page_no_str;
	const char *content;

	int page;
	int ref_page;
	
	/* split out the header line and the text */
	parts = g_strsplit (page_text, "\n", 3);
	if (!parts || !parts[0]) {
		g_strfreev (parts);
		return;
	}

	node = get_value_after (parts[0], "Node: ");
	up = get_value_after (parts[0], "Up: ");
	prev = get_value_after (parts[0], "Prev: ");
	next = get_value_after (parts[0], "Next: ");

	/* check to see if this page has been processed already */
	page = node2page (nodes2offsets, offsets2pages, node);
	if (!node || page < 0 || page >= num_pages || processed_table[page]) {
		g_free (node);
		g_free (up);
		g_free (prev);
		g_free (next);
		g_strfreev (parts);
		return;
	}
	processed_table[page] = 1;
	
	d (g_print ("-- Processing Page %s\n\tParent: %s\n", node, up ? up : "(none)"));

	iter = g_malloc0 (sizeof (GtkTreeIter));
	/* check to see if we need to process our parent and siblings */
	if (up && strcmp (up, "(dir)") && strcmp (up, "Top"))
	{
		ref_page = node2page (nodes2offsets, offsets2pages, up);
		if (ref_page >= 0 && ref_page < num_pages && !processed_table[ref_page])
		{
			d (g_print ("%% Processing Node %s\n", up));
			process_page (tree, nodes2offsets, offsets2pages,
				      nodes2iters, processed_table, num_pages,
				      page_list, page_list[ref_page]);
		}
	}
	if (prev && strcmp (prev, "(dir)"))
	{
		ref_page = node2page (nodes2offsets, offsets2pages, prev);
		if (ref_page >= 0 && ref_page < num_pages && !processed_table[ref_page])
		{
			d (g_print ("%% Processing Node %s\n", prev));
			process_page (tree, nodes2offsets, offsets2pages,
				      nodes2iters, processed_table, num_pages,
				      page_list, page_list[ref_page]);
		}
	}
	
	/* by this point our parent and older sibling should be processed */
	if (!up || !strcmp (up, "(dir)") || !strcmp (up, "Top"))
	{
		d (g_print ("\t> no parent\n"));
		prev_iter = (prev && strcmp (prev, "(dir)")) ?
			node2iter (nodes2iters, prev) : NULL;
		if (prev_iter && iter_has_parent (tree, prev_iter, NULL))
			gtk_tree_store_insert_after (tree, iter, NULL, prev_iter);
		else
			gtk_tree_store_append (tree, iter, NULL);
	}
	else if (!prev || !strcmp (prev, "(dir)") || !strcmp (prev, up))
	{
		d (g_print ("\t> no previous\n"));
		gtk_tree_store_append (tree, iter,
				       node2iter (nodes2iters, up));
	}
	else
	{
		d (g_print ("+++ Parent: %s Previous: %s\n", up, prev));
		up_iter = node2iter (nodes2iters, up);
		prev_iter = node2iter (nodes2iters, prev);
		if (prev_iter && iter_has_parent (tree, prev_iter, up_iter))
			gtk_tree_store_insert_after (tree, iter, up_iter, prev_iter);
		else
			gtk_tree_store_append (tree, iter, up_iter);
	}

	g_hash_table_insert (nodes2iters, g_strdup (node), iter);
	d (g_print ("size: %u\n", g_hash_table_size (nodes2iters)));

	page_no_str = g_strdup_printf ("%i", page);
	content = (parts[0] && parts[1] && parts[2]) ? parts[2] : "";

	gtk_tree_store_set (tree, iter,
			    COLUMN_PAGE_NO, page_no_str,
			    COLUMN_PAGE_NAME, node,
			    COLUMN_PAGE_CONTENT, content,
			    -1);

	g_free (page_no_str);
	g_free (node);
	g_free (up);
	g_free (prev);
	g_free (next);
	g_strfreev (parts);
}

static GHashTable *
build_nodes2offsets_from_pages (char **page_list)
{
	GHashTable *table;
	char **ptr;
	int pages = 0;
	int offset = 0;

	table = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);

	for (ptr = page_list; *ptr != NULL; ptr++) {
		if (page_type (*ptr) == PAGE_NODE) {
			const char *nl = strchr (*ptr, '\n');
			char *header = nl ? g_strndup (*ptr, (gsize) (nl - *ptr))
					  : g_strdup (*ptr);
			char *node = get_value_after (header, "Node: ");
			if (node) {
				g_hash_table_insert (table,
						     node,
						     g_strdup_printf ("%i", offset));
			}
			g_free (header);
		}
		offset += (int) strlen (*ptr);
		if (pages)
			offset += 2;
		pages++;
	}

	return table;
}

/**
 * Parse file into a GtkTreeStore containing useful information that we can
 * later convert into a nice XML document or something else.
 */
GtkTreeStore *
yelp_info_parser_parse_file (char *file)
{
	char **page_list;
	char **ptr;
	int pages;
	int offset;
	GHashTable *nodes2offsets = NULL;
	GHashTable *offsets2pages;
	GHashTable *nodes2iters;
	int *processed_table;
	GtkTreeStore *tree;
	int pt;
	char *str;
	char *base_dir;
	gboolean chained_info;
	
	str = open_info_file (file);
	if (!str)
		return NULL;

	page_list = g_strsplit (str, "\x1f\n", 0);
	g_free (str);
	str = NULL;

	base_dir = g_path_get_dirname (file);
	pages = 0;
	offset = 0;
	chained_info = FALSE;

	offsets2pages = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	
	for (ptr = page_list; *ptr != NULL; ptr++)
	{
		d (g_print ("page %i at offset %i\n", pages, offset));

		g_hash_table_insert (offsets2pages,
				     g_strdup_printf ("%i", offset),
				     GINT_TO_POINTER (pages));

		offset += (int) strlen (*ptr);
		if (pages)
			offset += 2;
		pages++;
		pt = page_type (*ptr);
		if (pt == PAGE_TAG_TABLE)
		{
			d (g_print ("Have the Tag Table\n"));
			nodes2offsets = process_tag_table (*ptr);
			break;
		}
		else if (pt == PAGE_INDIRECT)
		{
			d (g_print ("Have the indirect mapping table\n"));
			chained_info = TRUE;
			g_free (str);
			str = process_indirect_map (*ptr, base_dir);
		}
	}

	g_free (base_dir);

	if (chained_info)
	{
		/* this is a chained info file, and therefore will require
		 * more processing */
		g_strfreev (page_list);
		g_hash_table_destroy (offsets2pages);

		if (!str) {
			if (nodes2offsets)
				g_hash_table_destroy (nodes2offsets);
			return NULL;
		}
		
		pages = 0;
		offset = 0;
		
		page_list = g_strsplit (str, "\x1f\n", 0);
		offsets2pages = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
		
		g_free (str);
		str = NULL;
		
		for (ptr = page_list; *ptr != NULL; ptr++)
		{
			d (g_print ("page %i at offset %i\n", pages, offset));
			g_hash_table_insert (offsets2pages,
					     g_strdup_printf ("%i", offset),
					     GINT_TO_POINTER (pages));
			offset += (int) strlen (*ptr);
			if (pages)
				offset += 2;
			pages++;
		}
	}

	if (!nodes2offsets)
		nodes2offsets = build_nodes2offsets_from_pages (page_list);

	/* at this point we have two dictionaries,
	 * 	node names:offsets, and
	 * 	offsets:page numbers
	 * rather than consolidating these into one dictionary, we'll just
	 * chain our lookups */
	processed_table = g_malloc0 ((gsize) pages * sizeof (int));
	tree = gtk_tree_store_new (N_COLUMNS, G_TYPE_STRING, G_TYPE_STRING,
				   G_TYPE_STRING);
	nodes2iters = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);

	for (ptr = page_list; *ptr != NULL; ptr++)
	{
		if (page_type (*ptr) != PAGE_NODE)
			continue;
		process_page (tree, nodes2offsets, offsets2pages, nodes2iters,
			      processed_table, pages, page_list, *ptr);
	}

	g_strfreev (page_list);

	g_hash_table_destroy (nodes2offsets);
	g_hash_table_destroy (offsets2pages);
	g_hash_table_destroy (nodes2iters);
	g_free (processed_table);

	return tree;
}

/* End Part 1 */
/* Part 2: Parse Tree into XML */
static void
parse_tree_level (GtkTreeStore *tree, xmlNodePtr *node, GtkTreeIter iter)
{
	GtkTreeIter children;
	xmlNodePtr newnode;

	char *page_no;
	char *page_name;
	char *page_content;
	
	d (g_print ("Descended\n"));
	do
	{
		gtk_tree_model_get (GTK_TREE_MODEL (tree), &iter,
				    COLUMN_PAGE_NO, &page_no,
				    COLUMN_PAGE_NAME, &page_name,
				    COLUMN_PAGE_CONTENT, &page_content,
				    -1);
		d (g_print ("Got Section: %s\n", page_name));
		newnode = xmlNewTextChild (*node, NULL,
					   BAD_CAST "Section",
					   BAD_CAST (page_content ? page_content : ""));
		/* if we free the page content, now it's in the XML, we can
		 * save some memory */
		g_free (page_content);
		page_content = NULL;

		xmlNewProp (newnode, BAD_CAST "id", BAD_CAST (page_no ? page_no : ""));
		xmlNewProp (newnode, BAD_CAST "name", BAD_CAST (page_name ? page_name : ""));
		g_free (page_no);
		g_free (page_name);

		if (gtk_tree_model_iter_children (GTK_TREE_MODEL (tree),
						  &children,
						  &iter))
			parse_tree_level (tree, &newnode, children);
	}
	while (gtk_tree_model_iter_next (GTK_TREE_MODEL (tree), &iter));
	d (g_print ("Ascending\n"));
}

xmlDocPtr
yelp_info_parser_parse_tree (GtkTreeStore *tree)
{
	xmlDocPtr doc;
	xmlNodePtr node;
	GtkTreeIter iter;

	doc = xmlNewDoc (BAD_CAST "1.0");
	node = xmlNewNode (NULL, BAD_CAST "Info");
	xmlDocSetRootElement (doc, node);

	if (tree && gtk_tree_model_get_iter_first (GTK_TREE_MODEL (tree), &iter))
		parse_tree_level (tree, &node, iter);
	else
		d (g_print ("Empty tree?\n"));

	return doc;
}
