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
	gchar *steam_argv[] = {
		"zenity",
		"--question",
		"--title=Steam installer",
		"--icon-name=steam",
		"--width=600",
		"--ok-label=Install",
		"--cancel-label=Cancel",
		"--text=Steam is proprietary & binary-only software.",
		"--no-markup",
		"--default-cancel",
		"--modal",
		"--timeout=1",
		NULL
	};
	gchar *progress_argv[] = {
		"zenity",
		"--progress",
		"--title=Updating",
		"--text=Downloading...",
		"--pulsate",
		"--auto-close",
		"--auto-kill",
		"--no-cancel",
		"--time-remaining",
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

	opts = zenity_option_parse (12, steam_argv);
	g_assert (opts != NULL);
	g_assert_cmpint (opts->mode, ==, MODE_QUESTION);
	g_assert_cmpstr (opts->data->dialog_title, ==, "Steam installer");
	g_assert_cmpint (opts->data->width, ==, 600);
	g_assert_cmpstr (opts->data->ok_label, ==, "Install");
	g_assert_cmpstr (opts->data->cancel_label, ==, "Cancel");
	g_assert_true (opts->data->modal);
	g_assert_cmpint (opts->data->timeout_delay, ==, 1);
	g_assert_cmpstr (opts->msg_data->icon_name, ==, "steam");
	g_assert_true (opts->msg_data->no_markup);
	g_assert_true (opts->msg_data->default_cancel);
	zenity_option_free ();

	opts = zenity_option_parse (9, progress_argv);
	g_assert (opts != NULL);
	g_assert_cmpint (opts->mode, ==, MODE_PROGRESS);
	g_assert_true (opts->progress_data->pulsate);
	g_assert_true (opts->progress_data->autoclose);
	g_assert_true (opts->progress_data->auto_kill);
	g_assert_true (opts->progress_data->no_cancel);
	g_assert_true (opts->progress_data->time_remaining);
	zenity_option_free ();

	stripped = g_strdup ("hello\n");
	zenity_util_strip_newline (stripped);
	g_assert_cmpstr (stripped, ==, "hello");
	g_free (stripped);

	return 0;
}
