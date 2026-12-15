#ifndef DOWNLOAD_H
#define DOWNLOAD_H

#include <glib.h>

G_BEGIN_DECLS

typedef struct Download Download;

/* Receives the whole file, which is freed afterwards and has a null byte behind its end. After a failure contents is
 * NULL and reason is a text for the user. The download is over when this is called and must not be canceled any more.
 */
typedef void (*DownloadCallback) (const char *contents, gsize length, const char *reason, gpointer data);

/* Fetches the address in the background. The callback never runs before this function has returned. */
Download *download_start (const char *uri, DownloadCallback callback, gpointer data);

/* Stops the download. Its callback isn't called. */
void download_cancel (Download *download);

G_END_DECLS

#endif
