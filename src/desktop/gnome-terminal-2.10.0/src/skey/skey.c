/*
 * skey.c
 *		 Copyright (C) 1995 Kazuhiko Yamamoto
 *	      Kazuhiko Yamamoto <kazu@is.aist-nara.ac.jp>
 */

#include <string.h>
#include "btoe.h"
#include "skey.h"

#define MD5_LEN 16

/* Hashes the data and folds the 128 bits of the digest to 64 bits. */
static void
hash_to_key (const guint8 *data,
	     gsize         len,
	     guint8        key[SKEY_KEY_LEN])
{
	GChecksum *checksum;
	guint8 digest[MD5_LEN];
	gsize digest_len = sizeof digest;
	gsize i;

	checksum = g_checksum_new (G_CHECKSUM_MD5);
	g_checksum_update (checksum, data, (gssize) len);
	g_checksum_get_digest (checksum, digest, &digest_len);
	g_checksum_free (checksum);

	for (i = 0; i < SKEY_KEY_LEN; i++)
		key[i] = digest[i] ^ digest[i + SKEY_KEY_LEN];
}

gchar *
skey (guint        seq,
      const gchar *seed,
      const gchar *password)
{
	guint8 key[SKEY_KEY_LEN];
	gchar *text;
	gsize len, i;
	guint round;

	text = g_strconcat (seed, password, NULL);
	len = strlen (text);

	/* The algorithm is defined on 7-bit characters. */
	for (i = 0; i < len; i++)
		text[i] &= 0x7f;

	hash_to_key ((const guint8 *) text, len, key);
	g_free (text);

	for (round = 0; round < seq; round++)
		hash_to_key (key, sizeof key, key);

	return btoe (key);
}
