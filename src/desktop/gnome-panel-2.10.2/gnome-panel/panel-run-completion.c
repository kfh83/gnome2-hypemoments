/*
 * panel-run-completion.c: command and file name completion for the run dialog
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 */

#include <config.h>

#include "panel-run-completion.h"

#include <string.h>

struct _PanelRunCompletion {
	/* full names of the files in the folders of PATH */
	GPtrArray  *possible_executables;
	/* the texts to complete to */
	GHashTable *items;
	/* folder and first letter pairs whose files are in items */
	GHashTable *seen;
};

static GPtrArray *
list_possible_executables (void)
{
	GPtrArray   *files;
	const char  *path;
	char       **folders;

	files = g_ptr_array_new_with_free_func (g_free);

	path = g_getenv ("PATH");
	if (!path || !path [0])
		return files;

	folders = g_strsplit (path, G_SEARCHPATH_SEPARATOR_S, 0);
	for (gsize i = 0; folders [i]; i++) {
		const char *name;
		GDir       *dir;

		dir = g_dir_open (folders [i], 0, NULL);
		if (!dir)
			continue;

		while ((name = g_dir_read_name (dir)))
			g_ptr_array_add (files, g_build_filename (folders [i], name, NULL));

		g_dir_close (dir);
	}
	g_strfreev (folders);

	return files;
}

PanelRunCompletion *
panel_run_completion_new (void)
{
	PanelRunCompletion *completion;

	completion = g_new0 (PanelRunCompletion, 1);
	completion->possible_executables = list_possible_executables ();
	completion->items = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	completion->seen = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);

	return completion;
}

void
panel_run_completion_free (PanelRunCompletion *completion)
{
	if (!completion)
		return;

	g_ptr_array_unref (completion->possible_executables);
	g_hash_table_unref (completion->items);
	g_hash_table_unref (completion->seen);
	g_free (completion);
}

/* Takes over the name, which is in the encoding of the file system. */
static void
add_item (PanelRunCompletion *completion,
	  char               *name)
{
	char *item;

	item = g_filename_to_utf8 (name, -1, NULL, NULL, NULL);
	if (item)
		g_hash_table_add (completion->items, item);
	g_free (name);
}

static void
add_executables (PanelRunCompletion *completion,
		 char                first_letter)
{
	for (guint i = 0; i < completion->possible_executables->len; i++) {
		const char *filename = g_ptr_array_index (completion->possible_executables, i);
		char       *name;

		name = g_path_get_basename (filename);
		if (name [0] == first_letter &&
		    g_file_test (filename, G_FILE_TEST_IS_REGULAR) &&
		    g_file_test (filename, G_FILE_TEST_IS_EXECUTABLE))
			add_item (completion, name);
		else
			g_free (name);
	}
}

static void
add_files (PanelRunCompletion *completion,
	   const char         *folder,
	   const char         *item_prefix,
	   char                first_letter)
{
	const char *name;
	GDir       *dir;

	dir = g_dir_open (folder, 0, NULL);
	if (!dir)
		return;

	while ((name = g_dir_read_name (dir))) {
		const char *suffix;
		char       *filename;

		if (name [0] != first_letter)
			continue;

		filename = g_build_filename (folder, name, NULL);
		suffix = g_file_test (filename, G_FILE_TEST_IS_DIR) ? G_DIR_SEPARATOR_S : NULL;
		g_free (filename);

		add_item (completion, g_build_filename (item_prefix, name, suffix, NULL));
	}

	g_dir_close (dir);
}

static void
add_items_for (PanelRunCompletion *completion,
	       const char         *text)
{
	gboolean  is_command;
	char      first_letter;
	char     *filename;
	char     *folder;
	char     *item_prefix;
	char     *key;
	char     *name;

	filename = g_filename_from_utf8 (text, -1, NULL, NULL, NULL);
	if (!filename)
		return;

	name = g_path_get_basename (filename);
	first_letter = name [0];
	g_free (name);

	if (first_letter == G_DIR_SEPARATOR || first_letter == '.') {
		g_free (filename);
		return;
	}

	is_command = !strchr (filename, G_DIR_SEPARATOR);
	item_prefix = is_command ? g_strdup ("") : g_path_get_dirname (filename);

	key = g_strdup_printf ("%s%c%c", item_prefix, G_DIR_SEPARATOR, first_letter);
	if (g_hash_table_add (completion->seen, key)) {
		if (is_command)
			add_executables (completion, first_letter);

		if (g_path_is_absolute (filename))
			folder = g_strdup (item_prefix);
		else
			folder = g_build_filename (g_get_home_dir (), item_prefix, NULL);

		add_files (completion, folder, item_prefix, first_letter);
		g_free (folder);
	}

	g_free (item_prefix);
	g_free (filename);
}

char *
panel_run_completion_complete (PanelRunCompletion *completion,
			       const char         *text)
{
	GHashTableIter  iter;
	gpointer        item;
	const char     *common = NULL;
	gsize           length = 0;

	g_return_val_if_fail (completion != NULL, NULL);
	g_return_val_if_fail (text != NULL, NULL);

	if (!text [0])
		return NULL;

	add_items_for (completion, text);

	g_hash_table_iter_init (&iter, completion->items);
	while (g_hash_table_iter_next (&iter, &item, NULL)) {
		const char *name = item;
		gsize       i;

		if (!g_str_has_prefix (name, text))
			continue;

		if (!common) {
			common = name;
			length = strlen (name);
			continue;
		}

		for (i = 0; i < length && name [i] == common [i]; i++)
			;

		/* don't cut a character in two */
		while (((guchar) common [i] & 0xc0) == 0x80)
			i--;
		length = i;
	}

	return common ? g_strndup (common, length) : NULL;
}
