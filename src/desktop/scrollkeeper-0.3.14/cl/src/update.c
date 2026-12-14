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
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <glib/gi18n.h>
#include <glib/gstdio.h>
#include <scrollkeeper.h>

#define ORIGIN "scrollkeeper-update"

typedef struct {
	SkOutput output;
	/* The directories with OMF files. When two of them have a file of the same name, the earlier directory's is used. */
	char **omf_dirs;
	/* Registered files that still exist, by base name */
	GHashTable *registered;
	/* Found files to register, by base name. The array has them in the order they were found. */
	GHashTable *found;
	GPtrArray *install;
	GPtrArray *update;
	/* Used as a set */
	GHashTable *uninstall;
} Update;

static void G_GNUC_NORETURN
usage (const char *program)
{
	g_printerr (_("Usage: %s [-n] [-v] [-q] [-p <SCROLLKEEPER_DB_DIR>] [-o <OMF_DIR>]\n"), program);
	exit (EXIT_FAILURE);
}

/* The place of the file's directory in the list, counted from 0. Files elsewhere come after all others. */
static gsize
get_rank (const Update *update, const char *path)
{
	gsize i;

	for (i = 0; update->omf_dirs[i] != NULL; i++) {
		gsize length = strlen (update->omf_dirs[i]);
		if (strncmp (path, update->omf_dirs[i], length) == 0 && path[length] == '/')
			break;
	}
	return i;
}

static void
check_file (Update *update, const char *path)
{
	char *name = g_path_get_basename (path);
	const char *registered = g_hash_table_lookup (update->registered, name);
	const char *other = g_hash_table_lookup (update->found, name);

	if (registered != NULL && get_rank (update, registered) <= get_rank (update, path)) {
		g_free (name);
		return;
	}

	if (other != NULL) {
		sk_message (update->output, SK_OUTPUT_DEFAULT, ORIGIN, _("%s: warning: %s overrides %s\n"), ORIGIN, other, path);
		g_free (name);
		return;
	}

	if (registered != NULL)
		g_hash_table_add (update->uninstall, g_strdup (registered));

	g_ptr_array_add (update->install, g_strdup (path));
	g_hash_table_insert (update->found, name, g_strdup (path));
}

static gint
compare_names (gconstpointer a, gconstpointer b)
{
	return strcmp (*(const char *const *) a, *(const char *const *) b);
}

static void
scan_dir (Update *update, const char *path)
{
	GDir *dir = g_dir_open (path, 0, NULL);
	GPtrArray *names;
	const char *entry;

	if (dir == NULL)
		return;

	/* A fixed order gives the documents the same ids on every system. */
	names = g_ptr_array_new_with_free_func (g_free);
	while ((entry = g_dir_read_name (dir)) != NULL) {
		if (entry[0] != '.')
			g_ptr_array_add (names, g_strdup (entry));
	}
	g_dir_close (dir);
	g_ptr_array_sort (names, compare_names);

	for (gsize i = 0; i < names->len; i++) {
		char *child = g_build_filename (path, g_ptr_array_index (names, i), NULL);

		if (g_file_test (child, G_FILE_TEST_IS_DIR))
			scan_dir (update, child);
		else if (g_file_test (child, G_FILE_TEST_IS_REGULAR))
			check_file (update, child);
		g_free (child);
	}
	g_ptr_array_unref (names);
}

/* Sorts the registered files into those that are gone, those that changed and the rest. */
static void
check_registered (Update *update, const char *database_dir)
{
	GPtrArray *docs = sk_docs_read (database_dir);
	GHashTable *checked = g_hash_table_new (g_str_hash, g_str_equal);

	for (gsize i = 0; i < docs->len; i++) {
		const SkDoc *doc = g_ptr_array_index (docs, i);
		GStatBuf buf;

		if (!g_hash_table_add (checked, doc->omf_name))
			continue;

		if (g_stat (doc->omf_name, &buf) == 0) {
			g_hash_table_insert (update->registered, g_path_get_basename (doc->omf_name), g_strdup (doc->omf_name));
			if ((gint64) buf.st_mtime != doc->modified)
				g_ptr_array_add (update->update, g_strdup (doc->omf_name));
		}
		else if (errno == ENOENT)
			g_hash_table_add (update->uninstall, g_strdup (doc->omf_name));
	}

	g_hash_table_unref (checked);
	g_ptr_array_unref (docs);
}

/* The value of OMF_DIR in the configuration file, or NULL */
static char *
read_config (void)
{
	char *contents, *omf_dirs = NULL;
	char **lines;

	if (!g_file_get_contents (sk_config_file, &contents, NULL, NULL))
		return NULL;

	lines = g_strsplit (contents, "\n", -1);
	for (gsize i = 0; lines[i] != NULL; i++) {
		char *value = g_str_has_prefix (lines[i], "OMF_DIR") ? strchr (lines[i], '=') : NULL;

		if (value == NULL || *g_strstrip (++value) == '\0')
			continue;
		g_free (omf_dirs);
		omf_dirs = g_strdup (value);
	}

	g_strfreev (lines);
	g_free (contents);
	return omf_dirs;
}

int
main (int argc, char **argv)
{
	const char *database_dir = sk_database_dir;
	const char *option_dirs = NULL;
	char *omf_dirs;
	Update update = { .output = SK_OUTPUT_DEFAULT };
	GHashTableIter iter;
	gpointer name;

	sk_init ();

	for (int option; (option = getopt (argc, argv, "p:o:vqn")) != -1; ) {
		switch (option) {
		case 'p':
			database_dir = optarg;
			break;
		case 'o':
			option_dirs = optarg;
			break;
		case 'v':
			update.output = SK_OUTPUT_VERBOSE;
			break;
		case 'q':
			update.output = SK_OUTPUT_QUIET;
			break;
		case 'n':
			sk_allow_network ();
			break;
		default:
			usage (argv[0]);
		}
	}

	if (!sk_database_create (database_dir, update.output)) {
		sk_message (update.output, SK_OUTPUT_DEFAULT, ORIGIN, _("Could not create database.  Aborting update.\n"));
		return EXIT_FAILURE;
	}

	/* The option comes first, then the environment, the configuration file and the installation's own directory. */
	omf_dirs = g_strdup (option_dirs != NULL ? option_dirs : g_getenv ("OMF_DIR"));
	if (omf_dirs == NULL)
		omf_dirs = read_config ();
	if (omf_dirs == NULL)
		omf_dirs = g_strdup (sk_omf_dir);

	update.omf_dirs = g_strsplit (omf_dirs, ":", -1);
	update.registered = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);
	update.found = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_free);
	update.install = g_ptr_array_new_with_free_func (g_free);
	update.update = g_ptr_array_new_with_free_func (g_free);
	update.uninstall = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);
	g_free (omf_dirs);
	for (char **dir = update.omf_dirs; *dir != NULL; dir++) {
		char *path = **dir != '\0' ? g_canonicalize_filename (*dir, NULL) : g_strdup ("");
		g_free (*dir);
		*dir = path;
	}

	check_registered (&update, database_dir);
	for (char **dir = update.omf_dirs; *dir != NULL; dir++) {
		if (**dir == '\0')
			continue;
		if (g_file_test (*dir, G_FILE_TEST_IS_DIR))
			scan_dir (&update, *dir);
		else
			sk_message (update.output, SK_OUTPUT_VERBOSE, ORIGIN, _("%s: %s: is not a directory\n"), ORIGIN, *dir);
	}

	g_hash_table_iter_init (&iter, update.uninstall);
	while (g_hash_table_iter_next (&iter, &name, NULL)) {
		sk_message (update.output, SK_OUTPUT_VERBOSE, ORIGIN, _("Unregistering %s\n"), (const char *) name);
		sk_uninstall (name, database_dir, update.output);
	}

	for (gsize i = 0; i < update.update->len; i++) {
		name = g_ptr_array_index (update.update, i);
		if (g_hash_table_contains (update.uninstall, name))
			continue;

		sk_message (update.output, SK_OUTPUT_VERBOSE, ORIGIN, _("Updating %s\n"), (const char *) name);
		sk_uninstall (name, database_dir, update.output);
		if (!sk_install (name, database_dir, update.output))
			sk_message (update.output, SK_OUTPUT_DEFAULT, ORIGIN, _("Unable to complete update.  Could not register %s\n"), (const char *) name);
	}

	for (gsize i = 0; i < update.install->len; i++) {
		name = g_ptr_array_index (update.install, i);
		sk_message (update.output, SK_OUTPUT_VERBOSE, ORIGIN, _("Registering %s\n"), (const char *) name);
		if (!sk_install (name, database_dir, update.output))
			sk_message (update.output, SK_OUTPUT_DEFAULT, ORIGIN, _("Unable to register %s\n"), (const char *) name);
	}

	g_hash_table_unref (update.uninstall);
	g_ptr_array_unref (update.update);
	g_ptr_array_unref (update.install);
	g_hash_table_unref (update.found);
	g_hash_table_unref (update.registered);
	g_strfreev (update.omf_dirs);
	sk_cleanup ();
	return EXIT_SUCCESS;
}
