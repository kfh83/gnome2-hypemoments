#include <config.h>
#include <string.h>
#include <gtk/gtk.h>
#include "option.h"
#include "util.h"

int
main (int argc, char **argv)
{
	gchar *fake_argv[] = {
		"zenity",
		"--info",
		"--title=Test Title",
		"--text=Hello",
		NULL
	};
	ZenityParsingOptions *opts;
	gchar *stripped;

	gtk_init (&argc, &argv);

	opts = zenity_option_parse (4, fake_argv);
	g_assert (opts != NULL);
	g_assert_cmpint (opts->mode, ==, MODE_INFO);
	g_assert_cmpstr (opts->data->dialog_title, ==, "Test Title");
	g_assert_cmpstr (opts->msg_data->dialog_text, ==, "Hello");
	zenity_option_free ();

	stripped = g_strdup ("hello\n");
	zenity_util_strip_newline (stripped);
	g_assert_cmpstr (stripped, ==, "hello");
	g_free (stripped);

	return 0;
}
