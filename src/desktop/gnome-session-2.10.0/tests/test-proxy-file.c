#include <string.h>
#include <glib.h>
#include <glib/gstdio.h>
#include "smproxy.h"

WinInfo *win_head;

static WinInfo
make_window (const char *id, const char *name, const char *class, const char *title, char **command)
{
	WinInfo window = { .client_id = (char *) id, .wm_command = command, .wm_command_count = g_strv_length (command) };

	window.class.res_name = (char *) name;
	window.class.res_class = (char *) class;
	window.wm_name.value = (unsigned char *) title;
	return window;
}

/* Windows get their ids back, also when a part of their description is empty. */
static void
test_ids (void)
{
	char *plain[] = { (char *) "xterm", (char *) "-e", (char *) "vi", NULL };
	char *empty[] = { (char *) "xterm", (char *) "-T", (char *) "", NULL };
	WinInfo first = make_window ("id1", "xterm", "XTerm", "vi", plain);
	WinInfo second = make_window ("id2", "", "", "", empty);
	WinInfo other = make_window (NULL, "xclock", "XClock", "clock", plain);
	g_autofree char *file = NULL;

	first.next = &second;
	win_head = &first;
	file = WriteProxyFile ();
	g_assert_nonnull (file);
	ReadProxyFile (file);

	g_assert_cmpstr (LookupClientID (&second), ==, "id2");
	g_assert_null (LookupClientID (&other));
	g_assert_cmpstr (LookupClientID (&first), ==, "id1");
	/* An id belongs to one window. */
	g_assert_null (LookupClientID (&first));
	g_unlink (file);
}

/* A file that ends in the middle of an entry gives no entry. */
static void
test_truncated (void)
{
	char *command[] = { (char *) "a", (char *) "b", NULL };
	WinInfo window = make_window ("id3", "n", "c", "t", command);
	g_autofree char *file = NULL, *data = NULL;
	gsize length;

	win_head = &window;
	file = WriteProxyFile ();
	g_assert_nonnull (file);
	g_assert_true (g_file_get_contents (file, &data, &length, NULL));
	for (gsize size = 0; size < length; size++) {
		g_assert_true (g_file_set_contents (file, data, size, NULL));
		ReadProxyFile (file);
		g_assert_null (LookupClientID (&window));
	}
	g_unlink (file);
}

int
main (int argc, char **argv)
{
	g_test_init (&argc, &argv, NULL);
	g_setenv ("SM_SAVE_DIR", g_getenv ("TEST_FOLDER"), TRUE);
	g_test_add_func ("/proxy-file/ids", test_ids);
	g_test_add_func ("/proxy-file/truncated", test_truncated);
	return g_test_run ();
}
