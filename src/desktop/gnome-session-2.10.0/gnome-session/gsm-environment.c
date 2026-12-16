/* gsm-environment.c - Environment of the programs in the session.

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, see <https://www.gnu.org/licenses/>.  */

#include <config.h>

#include <string.h>

#include <glib.h>

#include "gsm-environment.h"

static gboolean
lists_folder (const char *list, const char *folder)
{
	g_auto (GStrv) entries = g_strsplit (list, G_SEARCHPATH_SEPARATOR_S, -1);
	gsize length = strlen (folder);
	int i;

	for (i = 0; entries[i] != NULL; i++)
		if (strncmp (entries[i], folder, length) == 0 && strspn (entries[i] + length, "/") == strlen (entries[i] + length))
			return TRUE;

	return FALSE;
}

/* Puts a folder in front of a list of folders, unless the list has it. The standard value is the one that programs
 * use when the variable isn't set. */
static void
add_folder (const char *variable, const char *folder, const char *standard)
{
	const char *list = g_getenv (variable);
	g_autofree char *longer = NULL;

	if (list == NULL || *list == '\0')
		list = standard;
	if (list != NULL && lists_folder (list, folder))
		return;

	longer = list != NULL ? g_strjoin (G_SEARCHPATH_SEPARATOR_S, folder, list, NULL) : g_strdup (folder);
	g_setenv (variable, longer, TRUE);
}

void
gsm_environment_set_up (void)
{
	const char *fontconfig_file = SYSCONFDIR "/xdg/gnome-2.10/fonts.conf";

	add_folder ("PATH", BINDIR, "/usr/local/bin:/usr/bin:/bin");
	add_folder ("XDG_CONFIG_DIRS", SYSCONFDIR "/xdg", "/etc/xdg");
	add_folder ("XDG_DATA_DIRS", DATADIR, "/usr/local/share:/usr/share");
	add_folder ("GTK_PATH", LIBDIR "/gtk-2.0", NULL);

	/* Enforce classic 2005 FreeType rendering (TrueType bytecode
	 * interpreter v35 and no stem darkening). */
	g_setenv ("FREETYPE_PROPERTIES", GSM_FREETYPE_PROPERTIES, TRUE);
	if (g_file_test (fontconfig_file, G_FILE_TEST_IS_REGULAR))
		g_setenv ("FONTCONFIG_FILE", fontconfig_file, TRUE);
}
