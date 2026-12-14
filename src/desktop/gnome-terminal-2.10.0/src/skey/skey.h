#ifndef __SKEY_H__
#define __SKEY_H__

#include <glib.h>

/*
 * Computes the one-time password with the given sequence number, as six
 * English words. Free the result with g_free().
 */
gchar *skey (guint        seq,
	     const gchar *seed,
	     const gchar *password);

#endif
