/* Reading the description of the release */
#include <locale.h>
#include <glib.h>
#include <glib/gstdio.h>

#include "version-info.h"

static VersionInfo *
load (const char *languages, const char *text)
{
	g_autofree char *path = NULL;
	VersionInfo *info;

	g_close (g_file_open_tmp ("version-XXXXXX", &path, NULL), NULL);
	g_file_set_contents (path, text, -1, NULL);
	g_setenv ("LANGUAGE", languages, TRUE);
	info = version_info_load (path);
	g_unlink (path);
	return info;
}

#define PARAGRAPHS "<description><p>Free\n desktop.</p><p xml:lang='de'>Freier Desktop.</p><p xml:lang='fr'>Bureau libre.</p>" \
	"<p>Strong.</p><p xml:lang='fr'>Fort.</p></description>"

static void
test_languages (void)
{
	const struct {
		const char *languages;
		const char *first;
		const char *second;
	} cases[] = {
		{"de:fr", "Freier Desktop.", "Fort."},
		{"fr:de", "Bureau libre.", "Fort."},
		{"de_AT", "Freier Desktop.", "Strong."},
		{"nl", "Free  desktop.", "Strong."},
	};
	gsize i;

	for (i = 0; i < G_N_ELEMENTS (cases); i++) {
		VersionInfo *info = load (cases[i].languages, "<gnome-version>" PARAGRAPHS "</gnome-version>");

		g_assert_cmpuint (g_strv_length (info->description), ==, 2);
		g_assert_cmpstr (info->description[0], ==, cases[i].first);
		g_assert_cmpstr (info->description[1], ==, cases[i].second);
		version_info_free (info);
	}
}

static void
test_version (void)
{
	VersionInfo *info = load ("C", "<!-- A comment --><gnome-version><platform>2</platform><minor>10</minor><micro>2</micro>"
				  "<distributor>A &amp; B</distributor><date>2005-06-28</date></gnome-version>");

	g_assert_cmpstr (info->version, ==, "2.10.2");
	g_assert_cmpstr (info->distributor, ==, "A & B");
	g_assert_cmpstr (info->date, ==, "06/28/05");
	version_info_free (info);

	info = load ("C", "<gnome-version><platform>2</platform><micro>2</micro><date>2005-99-99</date></gnome-version>");
	g_assert_cmpstr (info->version, ==, "2");
	g_assert_null (info->date);
	version_info_free (info);
}

static void
test_other_files (void)
{
	g_assert_null (load ("C", "<other/>"));
	g_assert_null (load ("C", "no XML"));
}

int
main (int argc, char **argv)
{
	setlocale (LC_ALL, "C.UTF-8");
	g_test_init (&argc, &argv, NULL);
	g_test_add_func ("/version-info/languages", test_languages);
	g_test_add_func ("/version-info/version", test_version);
	g_test_add_func ("/version-info/other-files", test_other_files);
	return g_test_run ();
}
