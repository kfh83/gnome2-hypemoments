/* The description of the GNOME release in gnome-version.xml */
#ifndef VERSION_INFO_H
#define VERSION_INFO_H

#include <glib.h>

/* A string is NULL when the file doesn't have it. */
typedef struct {
	char  *version;
	char  *distributor;
	char  *date;        /* in the form of the user's language */
	char **description; /* one paragraph each, in the user's language */
} VersionInfo;

/* Returns NULL when the file isn't a description of a release. */
VersionInfo *version_info_load (const char *file);
void         version_info_free (VersionInfo *info);

#endif
