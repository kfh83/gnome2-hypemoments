#include "skey.h"

/* The MD5 values of RFC 2289, appendix C */
static const struct {
	const char *password;
	const char *seed;
	guint seq;
	const char *words;
} cases[] = {
	{ "This is a test.", "test", 0, "INCH SEA ANNE LONG AHEM TOUR" },
	{ "This is a test.", "test", 1, "EASE OIL FUM CURE AWRY AVIS" },
	{ "This is a test.", "test", 99, "BAIL TUFT BITS GANG CHEF THY" },
	{ "AbCdEfGhIjK", "alpha1", 0, "FULL PEW DOWN ONCE MORT ARC" },
	{ "AbCdEfGhIjK", "alpha1", 1, "FACT HOOF AT FIST SITE KENT" },
	{ "AbCdEfGhIjK", "alpha1", 99, "BODE HOP JAKE STOW JUT RAP" },
	{ "OTP's are good", "correct", 0, "ULAN NEW ARMY FUSE SUIT EYED" },
	{ "OTP's are good", "correct", 1, "SKIM CULT LOB SLAM POE HOWL" },
	{ "OTP's are good", "correct", 99, "LONG IVY JULY AJAR BOND LEE" },
};

static void
test_passwords (void)
{
	for (gsize i = 0; i < G_N_ELEMENTS (cases); i++) {
		g_autofree char *words = skey (cases[i].seq, cases[i].seed, cases[i].password);

		g_assert_cmpstr (words, ==, cases[i].words);
	}
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/skey/passwords", test_passwords);

	return g_test_run ();
}
