#include <sys/stat.h>
#include <glib/gstdio.h>
#include <libgnome/libgnome.h>

static void
write_scores (const char *text)
{
	g_assert_true (g_file_set_contents ("games/game.level.scores", text, -1, NULL));
}

static void
check_scores (int expected, const float *values)
{
	g_auto (GStrv) names = NULL;
	g_autofree gfloat *scores = NULL;
	g_autofree time_t *times = NULL;
	int count, i;

	count = gnome_score_get_notable ("game", "level", &names, &scores, &times);
	g_assert_cmpint (count, ==, expected);
	for (i = 0; i < count; i++)
		g_assert_cmpfloat (scores[i], ==, values[i]);
}

static void
test_log (void)
{
	const float highest_first[] = { 30, 20, 10 };

	write_scores ("");
	g_assert_cmpint (gnome_score_log (10, "level", TRUE), ==, 1);
	g_assert_cmpint (gnome_score_log (30, "level", TRUE), ==, 1);
	g_assert_cmpint (gnome_score_log (20, "level", TRUE), ==, 2);
	check_scores (3, highest_first);
}

static void
test_full_list (void)
{
	const float values[] = { 9, 9, 9, 9, 9, 9, 9, 9, 9, 9 };
	GString *text = g_string_new (NULL);
	int i;

	for (i = 0; i < 10; i++)
		g_string_append (text, "9.0 1 Some One\n");
	write_scores (text->str);
	g_string_free (text, TRUE);
	g_assert_cmpint (gnome_score_log (5, "level", TRUE), ==, 0);
	check_scores (10, values);
}

static void
test_bad_lines (void)
{
	const float values[] = { 4 };
	g_auto (GStrv) names = NULL;
	g_autofree gfloat *scores = NULL;
	g_autofree time_t *times = NULL;

	write_scores ("4.0 5000000000 Some One\nnonsense\n");
	check_scores (1, values);
	g_assert_cmpint (gnome_score_get_notable ("game", "level", &names, &scores, &times), ==, 1);
	g_assert_cmpstr (names[0], ==, "Some One");
	g_assert_cmpint (times[0], ==, 5000000000);

	write_scores ("\n");
	g_assert_cmpint (gnome_score_log (1, "level", TRUE), ==, 1);
}

int
main (int argc, char **argv)
{
	/* The scores are in the current folder. */
	g_assert_cmpint (g_chdir (g_getenv ("HOME")), ==, 0);
	g_assert_cmpint (g_mkdir ("games", 0700), ==, 0);
	g_assert_cmpint (gnome_score_init ("game"), ==, 0);

	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/score/log", test_log);
	g_test_add_func ("/score/full-list", test_full_list);
	g_test_add_func ("/score/bad-lines", test_bad_lines);
	return g_test_run ();
}
