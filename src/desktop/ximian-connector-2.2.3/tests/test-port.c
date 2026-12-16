#include <config.h>
#include <glib.h>
#include <string.h>
#include "e2k-uri.h"
#include "e2k-path.h"
#include "xntlm.h"

int
main (void)
{
	E2kUri *uri;
	char *encoded, *decoded;
	GByteArray *neg;

	uri = e2k_uri_new ("exchange://user@example.com/;owa=https://mail.example.com/exchange/");
	g_assert (uri != NULL);
	g_assert_cmpstr (uri->protocol, ==, "exchange");
	g_assert_cmpstr (uri->user, ==, "user");
	g_assert_cmpstr (uri->host, ==, "example.com");
	e2k_uri_free (uri);

	encoded = e2k_uri_encode ("hello world", FALSE, NULL);
	g_assert_cmpstr (encoded, ==, "hello%20world");
	decoded = g_strdup (encoded);
	e2k_uri_decode (decoded);
	g_assert_cmpstr (decoded, ==, "hello world");
	g_free (encoded);
	g_free (decoded);

	neg = xntlm_negotiate ();
	g_assert (neg != NULL && neg->len > 8);
	g_assert (memcmp (neg->data, "NTLMSSP", 7) == 0);
	g_byte_array_free (neg, TRUE);

	return 0;
}
