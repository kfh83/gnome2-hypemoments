#include <signal.h>
#include <sys/resource.h>
#include <glib/gstdio.h>
#include <string.h>
#include "session.h"
#include <gconf/gconf-client.h>

static GnomeThumbnailFactory *factory;

static char *
in_home (const char *name)
{
	return g_build_filename (g_get_home_dir (), name, NULL);
}

static char *
save_image (const char *name, const char *type, int width, int height)
{
	g_autofree char *path = in_home (name);
	GdkPixbuf *image = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, width, height);

	gdk_pixbuf_fill (image, 0xff0000ff);
	g_assert_true (gdk_pixbuf_save (image, path, type, NULL, NULL));
	g_object_unref (image);
	return g_strconcat ("file://", path, NULL);
}

static void
assert_size (GdkPixbuf *image, int width, int height)
{
	g_assert_nonnull (image);
	g_assert_cmpint (gdk_pixbuf_get_width (image), ==, width);
	g_assert_cmpint (gdk_pixbuf_get_height (image), ==, height);
	g_object_unref (image);
}

static void
assert_red (GdkPixbuf *image)
{
	const guchar *pixel;

	g_assert_nonnull (image);
	pixel = gdk_pixbuf_get_pixels (image);
	g_assert_cmpint (pixel[0], >, 250);
	g_assert_cmpint (pixel[1], <, 5);
	g_assert_cmpint (pixel[2], <, 5);
}

/* The example of the freedesktop.org thumbnail specification */
static void
test_md5 (void)
{
	g_autofree char *md5 = gnome_thumbnail_md5 ("file:///home/jens/photos/me.png");

	g_assert_cmpstr (md5, ==, "c6ee772d9e49320e97ec29a7eb5b1697");
}

static void
test_save (void)
{
	const char *uri = "file:///somewhere/image";
	GdkPixbuf *image = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 10, 10);
	g_autofree char *expected = gnome_thumbnail_path_for_uri (uri, GNOME_THUMBNAIL_SIZE_NORMAL);
	g_autofree char *path = NULL;
	GnomeThumbnailFactory *other;

	g_assert_null (gnome_thumbnail_factory_lookup (factory, uri, 1234));
	gnome_thumbnail_factory_save_thumbnail (factory, image, uri, 1234);
	path = gnome_thumbnail_factory_lookup (factory, uri, 1234);
	g_assert_cmpstr (path, ==, expected);
	g_assert_null (gnome_thumbnail_factory_lookup (factory, uri, 1235));
	g_object_unref (image);

	/* A factory that reads the folder finds the same file. */
	other = gnome_thumbnail_factory_new (GNOME_THUMBNAIL_SIZE_NORMAL);
	g_free (path);
	path = gnome_thumbnail_factory_lookup (other, uri, 1234);
	g_assert_cmpstr (path, ==, expected);
	g_object_unref (other);
}

/* Nothing stays behind when the disk has no room for a thumbnail. */
static void
test_save_failure (void)
{
	GdkPixbuf *image = gdk_pixbuf_new (GDK_COLORSPACE_RGB, FALSE, 8, 10, 10);
	g_autofree char *folder = in_home (".thumbnails/normal");
	struct rlimit old, none;
	const char *name;
	GDir *dir;

	signal (SIGXFSZ, SIG_IGN);
	g_assert_cmpint (getrlimit (RLIMIT_FSIZE, &old), ==, 0);
	none = old;
	none.rlim_cur = 0;
	g_assert_cmpint (setrlimit (RLIMIT_FSIZE, &none), ==, 0);
	gnome_thumbnail_factory_save_thumbnail (factory, image, "file:///unsaved", 1);
	g_assert_cmpint (setrlimit (RLIMIT_FSIZE, &old), ==, 0);
	g_object_unref (image);
	g_assert_null (gnome_thumbnail_factory_lookup (factory, "file:///unsaved", 1));

	dir = g_dir_open (folder, 0, NULL);
	g_assert_nonnull (dir);
	while ((name = g_dir_read_name (dir)))
		g_assert_true (g_str_has_suffix (name, ".png"));
	g_dir_close (dir);
}

static void
test_failed (void)
{
	const char *uri = "file:///somewhere/broken";

	g_assert_true (gnome_thumbnail_factory_can_thumbnail (factory, uri, "image/png", 7));
	gnome_thumbnail_factory_create_failed_thumbnail (factory, uri, 7);
	g_assert_true (gnome_thumbnail_factory_has_valid_failed_thumbnail (factory, uri, 7));
	g_assert_false (gnome_thumbnail_factory_can_thumbnail (factory, uri, "image/png", 7));
	g_assert_true (gnome_thumbnail_factory_can_thumbnail (factory, uri, "image/png", 8));
	g_assert_false (gnome_thumbnail_factory_can_thumbnail (factory, uri, NULL, 8));
}

static void
test_generate (void)
{
	g_autofree char *png = save_image ("image.png", "png", 256, 100);
	g_autofree char *jpeg = save_image ("image.jpeg", "jpeg", 2560, 1000);
	g_autofree char *thin = save_image ("thin.png", "png", 1000, 1);
	GdkPixbuf *image;

	assert_size (gnome_thumbnail_factory_generate_thumbnail (factory, png, "image/png"), 128, 50);
	image = gnome_thumbnail_factory_generate_thumbnail (factory, jpeg, "image/jpeg");
	assert_red (image);
	assert_size (image, 128, 50);
	assert_size (gnome_thumbnail_factory_generate_thumbnail (factory, thin, "image/png"), 128, 1);
	g_assert_null (gnome_thumbnail_factory_generate_thumbnail (factory, "file:///nonexistent", "image/jpeg"));
}

/* A program from GConf makes the thumbnails of a type that gdk-pixbuf doesn't know. */
static void
test_script (void)
{
	GConfClient *client = gconf_client_get_default ();
	g_autofree char *uri = save_image ("it's.x", "png", 20, 10);
	GnomeThumbnailFactory *other;

	g_assert_true (gconf_client_set_bool (client, "/desktop/gnome/thumbnailers/application@x-test/enable", TRUE, NULL));
	g_assert_true (gconf_client_set_string (client, "/desktop/gnome/thumbnailers/application@x-test/command", "cp %i %o", NULL));
	gconf_client_suggest_sync (client, NULL);

	other = gnome_thumbnail_factory_new (GNOME_THUMBNAIL_SIZE_NORMAL);
	g_assert_true (gnome_thumbnail_factory_can_thumbnail (other, uri, "application/x-test", 1));
	assert_size (gnome_thumbnail_factory_generate_thumbnail (other, uri, "application/x-test"), 20, 10);
	g_object_unref (other);
	g_object_unref (client);
}

/* A file that doesn't exist has no type. */
static void
test_icon_lookup (void)
{
	GnomeIconLookupResultFlags result;
	g_autofree char *icon = NULL;
	g_autofree char *uri = save_image ("small.png", "png", 10, 10);

	icon = gnome_icon_lookup_sync (gtk_icon_theme_get_default (), factory, "file:///nonexistent", NULL,
				       GNOME_ICON_LOOKUP_FLAGS_SHOW_SMALL_IMAGES_AS_THEMSELVES, &result);
	g_assert_cmpstr (icon, ==, "gnome-fs-regular");

	g_free (icon);
	icon = gnome_icon_lookup_sync (gtk_icon_theme_get_default (), factory, uri, NULL,
				       GNOME_ICON_LOOKUP_FLAGS_SHOW_SMALL_IMAGES_AS_THEMSELVES, &result);
	g_assert_cmpstr (icon, ==, uri + strlen ("file://"));
}

typedef struct {
	GnomeVFSResult result;
	gboolean       loaded, done;
	int            width;
} Load;

static void
load_cb (GnomeGdkPixbufAsyncHandle *handle, GnomeVFSResult result, GdkPixbuf *image, gpointer data)
{
	Load *load = data;

	g_assert_false (load->loaded);
	load->loaded = TRUE;
	load->result = result;
	load->width = image ? gdk_pixbuf_get_width (image) : 0;
}

static void
done_cb (GnomeGdkPixbufAsyncHandle *handle, gpointer data)
{
	((Load *) data)->done = TRUE;
}

static Load
load_image (const char *uri)
{
	Load load = { 0 };

	gnome_gdk_pixbuf_new_from_uri_async (uri, load_cb, done_cb, &load);
	while (!load.done)
		gtk_main_iteration ();
	run_pending ();
	g_assert_true (load.loaded);
	return load;
}

static void
test_load (void)
{
	g_autofree char *uri = save_image ("load.png", "png", 300, 20);
	g_autofree char *text = in_home ("text");
	g_autofree char *text_uri = g_strconcat ("file://", text, NULL);
	g_autofree char *content = g_strnfill (20000, 'x');
	Load load;

	load = load_image (uri);
	g_assert_cmpint (load.result, ==, GNOME_VFS_OK);
	g_assert_cmpint (load.width, ==, 300);

	g_assert_true (g_file_set_contents (text, content, -1, NULL));
	load = load_image (text_uri);
	g_assert_cmpint (load.result, ==, GNOME_VFS_ERROR_WRONG_FORMAT);
	g_assert_cmpint (load.width, ==, 0);

	load = load_image ("file:///nonexistent");
	g_assert_cmpint (load.result, ==, GNOME_VFS_ERROR_NOT_FOUND);
}

int
main (int argc, char **argv)
{
	GnomeProgram *program = start_session ("test-thumbnail", argc, argv);
	int result;

	factory = gnome_thumbnail_factory_new (GNOME_THUMBNAIL_SIZE_NORMAL);
	g_test_add_func ("/thumbnail/md5", test_md5);
	g_test_add_func ("/thumbnail/save", test_save);
	g_test_add_func ("/thumbnail/save-failure", test_save_failure);
	g_test_add_func ("/thumbnail/failed", test_failed);
	g_test_add_func ("/thumbnail/generate", test_generate);
	g_test_add_func ("/thumbnail/script", test_script);
	g_test_add_func ("/thumbnail/icon-lookup", test_icon_lookup);
	g_test_add_func ("/thumbnail/load", test_load);
	result = g_test_run ();
	g_object_unref (factory);
	run_pending ();
	g_object_unref (program);
	g_assert_cmpint (bonobo_ui_debug_shutdown (), ==, 0);
	return result;
}
