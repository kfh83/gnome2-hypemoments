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
#include <errno.h>
#include <glib/gi18n.h>
#include <scrollkeeper.h>

static gboolean
make_directory (const char *path, SkOutput output)
{
	if (g_mkdir_with_parents (path, 0755) == 0)
		return TRUE;

	sk_message (output, SK_OUTPUT_DEFAULT, "(create_database)", _("Could not create directory %s : %s\n"), path, g_strerror (errno));
	return FALSE;
}

static gboolean
copy_file (const char *source, const char *dir, const char *name, SkOutput output)
{
	char *target = g_build_filename (dir, name, NULL);
	char *contents = NULL;
	gsize length;
	GError *error = NULL;
	gboolean copied;

	copied = g_file_get_contents (source, &contents, &length, &error) &&
		g_file_set_contents (target, contents, (gssize) length, &error);
	if (!copied) {
		sk_message (output, SK_OUTPUT_DEFAULT, "(create_database)", "%s\n", error->message);
		g_error_free (error);
	}

	g_free (contents);
	g_free (target);
	return copied;
}

/* Copies the category trees of one language. */
static gboolean
copy_template (const char *database_dir, const char *template, const char *language, SkOutput output)
{
	char *source = g_build_filename (sk_template_dir, template, "scrollkeeper_cl.xml", NULL);
	char *target = g_build_filename (database_dir, language, NULL);
	gboolean copied;

	copied = make_directory (target, output) &&
		copy_file (source, target, "scrollkeeper_cl.xml", output) &&
		copy_file (source, target, "scrollkeeper_extended_cl.xml", output);
	g_free (source);
	g_free (target);
	return copied;
}

gboolean
sk_database_add_language (const char *database_dir, const char *language, SkOutput output)
{
	return copy_template (database_dir, "C", language, output);
}

/* Fills an empty database with the category trees of every language. */
gboolean
sk_database_create (const char *database_dir, SkOutput output)
{
	static const char *const document_dirs[] = { "TOC", "index" };
	const char *name;
	gboolean created = TRUE;
	GError *error = NULL;
	GDir *dir;

	if (!make_directory (database_dir, output))
		return FALSE;

	dir = g_dir_open (database_dir, 0, NULL);
	name = dir != NULL ? g_dir_read_name (dir) : NULL;
	if (dir != NULL)
		g_dir_close (dir);
	if (name != NULL)
		return TRUE;

	dir = g_dir_open (sk_template_dir, 0, &error);
	if (dir == NULL) {
		sk_message (output, SK_OUTPUT_DEFAULT, "(create_database)", "%s\n", error->message);
		g_error_free (error);
		return FALSE;
	}

	while (created && (name = g_dir_read_name (dir)) != NULL)
		created = copy_template (database_dir, name, name, output);
	g_dir_close (dir);

	for (gsize i = 0; created && i < G_N_ELEMENTS (document_dirs); i++) {
		char *path = g_build_filename (database_dir, document_dirs[i], NULL);
		created = make_directory (path, output);
		g_free (path);
	}

	return created;
}
