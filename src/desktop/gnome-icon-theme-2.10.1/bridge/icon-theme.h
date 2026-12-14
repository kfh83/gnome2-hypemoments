/* The icons of an installed theme */
#ifndef ICON_THEME_H
#define ICON_THEME_H

#include <gio/gio.h>

typedef struct {
	char     *path;
	gsize     folder;	/* Index into the folders of the theme */
} Icon;

typedef struct {
	char       *name;
	GKeyFile   *index;
	GPtrArray  *folders;	/* Names in the index, without those for screens with a scale */
	GHashTable *icons;	/* Icon name to a GPtrArray of Icon */
} IconTheme;

/* The folders that hold themes, the first one first */
GPtrArray *icon_folders_new  (void);

IconTheme *icon_theme_load   (const char *name, GPtrArray *icon_folders, GError **error);
void       icon_theme_free   (IconTheme *theme);

/* The value of a key in the [Icon Theme] group, split at its commas. Never NULL. */
char     **icon_theme_list   (IconTheme *theme, const char *key);

gboolean   icon_theme_is_mime_folder (IconTheme *theme, gsize folder);

#endif
