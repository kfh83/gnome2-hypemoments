/* copyright (C) 2001 Sun Microsystems, Inc. and Dan Mueth */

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

#ifndef SCROLLKEEPER_H
#define SCROLLKEEPER_H

#include <glib.h>
#include <libxml/tree.h>

/* How much a program prints. The log file gets every message. */
typedef enum {
	SK_OUTPUT_QUIET,
	SK_OUTPUT_DEFAULT,
	SK_OUTPUT_VERBOSE
} SkOutput;

typedef gint64 SkDocId;

/* A registered document: one line of the database's scrollkeeper_docs file */
typedef struct {
	char *omf_name;
	SkDocId id;
	char *url;
	gint64 modified;
	char *locale;
} SkDoc;

typedef struct {
	const char *stylesheet;
	const char *output;
} SkTransform;

/* Where the installation keeps its files */
extern const char *const sk_locale_dir;
extern const char *const sk_database_dir;
extern const char *const sk_template_dir;
extern const char *const sk_stylesheet_dir;
extern const char *const sk_dtd_dir;
extern const char *const sk_omf_dir;
extern const char *const sk_config_file;
extern const char *const sk_log_file;

void sk_init (void);
void sk_allow_network (void);
void sk_cleanup (void);

/* Prints the message when the program's output is at least at the given level. */
void sk_message (SkOutput output, SkOutput level, const char *origin, const char *format, ...) G_GNUC_PRINTF (4, 5);

gboolean sk_is_element (const xmlNode *node, const char *name);
/* The parent's first child element with the name, or NULL */
xmlNodePtr sk_find_child (const xmlNode *parent, const char *name);

GPtrArray *sk_docs_read (const char *database_dir);
gboolean sk_docs_write (const char *database_dir, GPtrArray *docs);
/* Returns the new document's id, or a negative number when the database can't be written. */
SkDocId sk_docs_add (const char *database_dir, const char *omf_name, const char *url, const char *locale);

gboolean sk_database_create (const char *database_dir, SkOutput output);
/* Adds a language whose category names aren't translated. It gets the English ones. */
gboolean sk_database_add_language (const char *database_dir, const char *language, SkOutput output);
gboolean sk_install (const char *omf_name, const char *database_dir, SkOutput output);
void sk_uninstall (const char *omf_name, const char *database_dir, SkOutput output);
xmlDocPtr sk_merge_content_lists (const char *database_dir, const char *base_locale, const char *basename);
gboolean sk_apply_stylesheets (const char *input_file, const char *type, const SkTransform *transforms, gsize count, SkOutput output);
gboolean sk_update_url (const char *omf_name, const char *url, const char *new_omf_name);

#endif /* SCROLLKEEPER_H */
