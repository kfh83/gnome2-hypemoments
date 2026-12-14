/* Finding the module that an interface requires. */
#include <unistd.h>
#include <string.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <glade/glade.h>

#define REQUIRES(name) "<?xml version=\"1.0\"?><glade-interface><requires lib='" name "'/>" \
	"<widget class='TestWidget' id='widget'/></glade-interface>"

static void
test_search_path(void)
{
	GladeXML *xml = glade_xml_new_from_buffer(REQUIRES("testwidget"), strlen(REQUIRES("testwidget")), NULL, NULL);

	g_assert_nonnull(xml);
	g_assert_cmpstr(G_OBJECT_TYPE_NAME(glade_xml_get_widget(xml, "widget")), ==, "TestWidget");
	g_object_unref(xml);
}

/* The current folder holds a module of that name, but the path doesn't list the folder. */
static void
test_current_folder(void)
{
	g_test_expect_message("libglade", G_LOG_LEVEL_WARNING, "Could not load support for `stray'*");
	glade_require("stray");
	g_test_assert_expected_messages();
}

int
main(int argc, char **argv)
{
	char *path, *search_path, *folder, *stray;
	int result;

	gtk_test_init(&argc, &argv, NULL);
	g_assert_cmpint(argc, ==, 2);
	folder = g_dir_make_tmp("libglade-XXXXXX", NULL);
	g_assert_nonnull(folder);
	stray = g_build_filename(folder, "libstray." G_MODULE_SUFFIX, NULL);
	g_assert_cmpint(symlink(argv[1], stray), ==, 0);
	g_assert_cmpint(g_chdir(folder), ==, 0);

	/* An empty entry, such as the one after a separator at the end, doesn't count as the current folder. */
	path = g_path_get_dirname(argv[1]);
	search_path = g_strconcat(path, G_SEARCHPATH_SEPARATOR_S, NULL);
	g_setenv("LIBGLADE_MODULE_PATH", search_path, TRUE);
	g_free(search_path);
	g_free(path);

	g_test_add_func("/module/search-path", test_search_path);
	g_test_add_func("/module/current-folder", test_current_folder);
	result = g_test_run();

	g_unlink(stray);
	g_assert_cmpint(g_chdir("/"), ==, 0);
	g_rmdir(folder);
	g_free(stray);
	g_free(folder);
	return result;
}
