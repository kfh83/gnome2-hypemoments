#include <config.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include "calctool.h"
#include "mpmath.h"
#include "ce_parser.h"
#include "lr_parser.h"
#include "syntax_translation.h"

Vars v;

void doerr (char *s) { (void) s; v->error = 1; }
void show_error (char *s) { (void) s; v->error = 1; }
void initialise (void) {}
void do_factorial (int s[MP_SIZE], int t[MP_SIZE]) { (void) s; (void) t; }
char *make_number (int *m, int b, BOOLEAN i, BOOLEAN t) { (void) m; (void) b; (void) i; (void) t; return ""; }
void show_display (int *m) { (void) m; }
void clear_display (int i) { (void) i; }
int do_rcl_reg (int r, int val[MP_SIZE]) { (void) r; memset (val, 0, sizeof (int) * MP_SIZE); return 0; }
int do_sto_reg (int r, int val[MP_SIZE]) { (void) r; (void) val; return 0; }
int do_tfunc (int s[MP_SIZE], int t[MP_SIZE], enum trig_func f) { (void) s; (void) t; (void) f; return 0; }
char *gc_strdup (char *s) { return s ? strdup (s) : NULL; }
void calc_fact (int s[MP_SIZE], int t[MP_SIZE]) { (void) s; (void) t; }
void calc_epowy (int s[MP_SIZE], int t[MP_SIZE]) { (void) s; (void) t; }
void MPstr_to_num (char *str, enum base_type base, int *mpval)
{
	double val = strtod (str, NULL);
	(void) base;
	mpcdm (&val, mpval);
}

int
main (int argc, char **argv)
{
	struct calcVars vars;
	int acc = MAX_DIGITS + 12, size = MP_SIZE;
	int six = 6, seven = 7;
	int a[MP_SIZE], b[MP_SIZE], res[MP_SIZE];
	double d;

	(void) argc;
	(void) argv;

	memset (&vars, 0, sizeof (vars));
	v = &vars;
	v->base = DEC;
	v->ttype = DEG;
	v->accuracy = 9;
	v->radix = ".";
	v->tsep = ",";
	mpset (&acc, &size, &size);
	build_word_map ();

	mpcim (&six, a);
	mpcim (&seven, b);
	mpmul (a, b, res);
	mpcmd (res, &d);
	g_assert_cmpfloat (fabs (d - 42.0), <, 1e-9);

	g_assert_cmpint (ce_parse ("2+3*4", res), ==, 0);
	mpcmd (res, &d);
	g_assert_cmpfloat (fabs (d - 14.0), <, 1e-9);

	g_assert_cmpint (lr_parse ("2+3*4", res), ==, 0);
	mpcmd (res, &d);
	g_assert_cmpfloat (fabs (d - 20.0), <, 1e-9);

	return 0;
}
