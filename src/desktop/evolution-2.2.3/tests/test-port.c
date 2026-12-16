#include <config.h>
#include <string.h>
#include <glib.h>
#include "e-util/e-uid.h"
#include "e-util/e-html-utils.h"
#include "e-util/md5-utils.h"

int
main (void)
{
	gchar *uid1, *uid2;
	gchar *html;
	guchar digest[16];

	uid1 = e_uid_new ();
	uid2 = e_uid_new ();
	g_assert (uid1 != NULL && uid1[0] != '\0');
	g_assert (uid2 != NULL && uid2[0] != '\0');
	g_assert_cmpstr (uid1, !=, uid2);
	g_free (uid1);
	g_free (uid2);

	html = e_text_to_html ("Hello <world> & friends", E_TEXT_TO_HTML_CONVERT_NL);
	g_assert (html != NULL);
	g_assert (strstr (html, "&lt;world&gt;") != NULL);
	g_assert (strstr (html, "&amp;") != NULL);
	g_free (html);

	md5_get_digest ("abc", 3, digest);
	g_assert_cmphex (digest[0], ==, 0x90);
	g_assert_cmphex (digest[1], ==, 0x01);

	return 0;
}
