#ifndef __BTOE_H__
#define __BTOE_H__

#include <glib.h>

#define SKEY_KEY_LEN 8

/* Encodes a key as six English words. Free the result with g_free(). */
gchar *btoe (const guint8 key[SKEY_KEY_LEN]);

#endif
