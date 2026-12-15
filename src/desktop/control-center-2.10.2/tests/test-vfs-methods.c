/* Tests for fontilus and themus VFS methods, gnome-thumbnail-font, and themus-properties-view */

#include <config.h>

#include <string.h>
#include <gmodule.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <libgnomevfs/gnome-vfs.h>

#include "vfs-methods/themus/themus-properties-view.h"

static char *fake_home;
static char *thumbnailer_bin;
static char *font_method_so;
static char *theme_method_so;
static char *font_conf_src;
static char *theme_conf_src;

static void
collect_system_fonts (const char *dir, GPtrArray *out, guint max_fonts)
{
	GDir *d = g_dir_open (dir, 0, NULL);
	const char *name;

	if (d == NULL)
		return;
	while ((name = g_dir_read_name (d)) != NULL && out->len < max_fonts) {
		g_autofree char *full = g_build_filename (dir, name, NULL);
		if (g_file_test (full, G_FILE_TEST_IS_DIR))
			collect_system_fonts (full, out, max_fonts);
		else if (g_str_has_suffix (name, ".ttf") || g_str_has_suffix (name, ".otf"))
			g_ptr_array_add (out, g_strdup (full));
	}
	g_dir_close (d);
}

static char *
find_any_system_font (const char *dir)
{
	GPtrArray *fonts = g_ptr_array_new_with_free_func (g_free);
	char *res = NULL;

	collect_system_fonts (dir, fonts, 1);
	if (fonts->len > 0)
		res = g_strdup (g_ptr_array_index (fonts, 0));
	g_ptr_array_unref (fonts);
	return res;
}

static void
test_font_method_vfs (void)
{
	GnomeVFSDirectoryHandle *handle = NULL;
	GnomeVFSFileInfo *info;
	GnomeVFSResult res;
	int count = 0;

	/* Opening fonts:/// triggers update_font_list() which previously allocated nfont
	 * slots and wrote font_names[nfont] = NULL (1-slot heap buffer overflow under ASan). */
	res = gnome_vfs_directory_open (&handle, "fonts:///", GNOME_VFS_FILE_INFO_DEFAULT);
	g_assert_cmpint (res, ==, GNOME_VFS_OK);

	info = gnome_vfs_file_info_new ();
	while ((res = gnome_vfs_directory_read_next (handle, info)) == GNOME_VFS_OK) {
		g_assert_nonnull (info->name);
		count++;
		gnome_vfs_file_info_clear (info);
	}
	g_assert_cmpint (res, ==, GNOME_VFS_ERROR_EOF);
	g_assert_cmpint (count, >, 0);

	gnome_vfs_file_info_unref (info);
	g_assert_cmpint (gnome_vfs_directory_close (handle), ==, GNOME_VFS_OK);

	/* Invoke vfs_module_shutdown() on the loaded font-method module to exercise
	 * g_strfreev(font_names), which previously read past the non-NUL-terminated array. */
	{
		GModule *mod = g_module_open (font_method_so, G_MODULE_BIND_LAZY);
		gpointer sym = NULL;

		g_assert_nonnull (mod);
		g_assert_true (g_module_symbol (mod, "vfs_module_shutdown", &sym));
		((void (*)(gpointer)) sym) (NULL);
		g_module_close (mod);
	}
}

static void
test_font_thumbnailer (void)
{
	g_autofree char *font_path = find_any_system_font ("/usr/share/fonts");
	g_autofree char *out_png = g_build_filename (fake_home, "font-thumb.png", NULL);
	g_autofree char *bad_font = g_build_filename (fake_home, "not-a-font.ttf", NULL);
	g_autofree char *stderr_text = NULL;
	g_autoptr (GError) err = NULL;
	GdkPixbuf *pixbuf;
	int exit_status = 0;

	g_assert_nonnull (font_path);
	{
		char *argv[] = { thumbnailer_bin, font_path, out_png, NULL };
		g_assert_true (g_spawn_sync (NULL, argv, NULL, 0, NULL, NULL, NULL, &stderr_text, &exit_status, &err));
		g_assert_no_error (err);
		g_assert_cmpint (exit_status, ==, 0);
		g_clear_pointer (&stderr_text, g_free);
	}

	pixbuf = gdk_pixbuf_new_from_file (out_png, &err);
	g_assert_no_error (err);
	g_assert_nonnull (pixbuf);
	g_assert_cmpint (gdk_pixbuf_get_width (pixbuf), >, 0);
	g_assert_cmpint (gdk_pixbuf_get_height (pixbuf), >, 0);
	g_object_unref (pixbuf);

	/* On an invalid font file, get_ft_error() must report a real FreeType error string,
	 * not "unknown" (proving the #undef FTERRORS_H_ FreeType 2.13 fix). */
	g_assert_true (g_file_set_contents (bad_font, "definitely not a font file", -1, &err));
	g_assert_no_error (err);
	{
		char *argv[] = { thumbnailer_bin, bad_font, out_png, NULL };
		g_assert_true (g_spawn_sync (NULL, argv, NULL, 0, NULL, NULL, NULL, &stderr_text, &exit_status, &err));
		g_assert_no_error (err);
		g_assert_cmpint (exit_status, !=, 0);
		g_assert_nonnull (stderr_text);
		g_assert_null (strstr (stderr_text, ": unknown"));
		g_assert_nonnull (strstr (stderr_text, "invalid stream operation"));
	}
}

static void
test_theme_method_vfs (void)
{
	g_autofree char *meta_dir = g_build_filename (fake_home, ".themes", "VfsTestTheme", NULL);
	g_autofree char *meta_file = g_build_filename (meta_dir, "index.theme", NULL);
	g_autoptr (GError) err = NULL;
	GnomeVFSDirectoryHandle *handle = NULL;
	GnomeVFSFileInfo *info;
	GnomeVFSResult res;
	gboolean found = FALSE;

	g_assert_cmpint (g_mkdir_with_parents (meta_dir, 0755), ==, 0);
	g_assert_true (g_file_set_contents (meta_file,
		"[Desktop Entry]\n"
		"Type=X-GNOME-Metatheme\n"
		"Name=VfsTestTheme\n"
		"Comment=VFS test theme\n"
		"[X-GNOME-Metatheme]\n"
		"GtkTheme=Simple\n"
		"MetacityTheme=Simple\n"
		"IconTheme=gnome\n", -1, &err));
	g_assert_no_error (err);

	res = gnome_vfs_directory_open (&handle, "themes:///", GNOME_VFS_FILE_INFO_DEFAULT);
	g_assert_cmpint (res, ==, GNOME_VFS_OK);

	info = gnome_vfs_file_info_new ();
	while ((res = gnome_vfs_directory_read_next (handle, info)) == GNOME_VFS_OK) {
		if (g_strcmp0 (info->name, "VfsTestTheme") == 0)
			found = TRUE;
		gnome_vfs_file_info_clear (info);
	}
	g_assert_cmpint (res, ==, GNOME_VFS_ERROR_EOF);
	g_assert_true (found);

	gnome_vfs_file_info_unref (info);
	g_assert_cmpint (gnome_vfs_directory_close (handle), ==, GNOME_VFS_OK);

	/* Stat our test theme via themes:///VfsTestTheme. */
	info = gnome_vfs_file_info_new ();
	res = gnome_vfs_get_file_info ("themes:///VfsTestTheme", info, GNOME_VFS_FILE_INFO_GET_MIME_TYPE);
	g_assert_cmpint (res, ==, GNOME_VFS_OK);
	g_assert_cmpstr (info->mime_type, ==, "application/x-gnome-theme-installed");
	gnome_vfs_file_info_unref (info);
}

/* Dummy GTypeModule so we can instantiate ThemusPropertiesView without Nautilus. */
typedef struct {
	GTypeModule parent;
} TestModule;
typedef struct {
	GTypeModuleClass parent_class;
} TestModuleClass;

static gboolean
test_module_load (GTypeModule *module)
{
	return TRUE;
}

static void
test_module_unload (GTypeModule *module)
{
}

static void
test_module_class_init (gpointer g_class, gpointer class_data)
{
	GTypeModuleClass *klass = G_TYPE_MODULE_CLASS (g_class);
	klass->load = test_module_load;
	klass->unload = test_module_unload;
}

static GType
test_module_get_type (void)
{
	static GType type = 0;
	if (!type) {
		static const GTypeInfo info = {
			sizeof (TestModuleClass), NULL, NULL,
			test_module_class_init, NULL, NULL,
			sizeof (TestModule), 0, NULL, NULL
		};
		type = g_type_register_static (G_TYPE_TYPE_MODULE, "TestThemusModule", &info, 0);
	}
	return type;
}

static void
test_themus_properties_view_null_theme (void)
{
	GTypeModule *module = g_object_new (test_module_get_type (), NULL);
	GtkWidget *view;

	g_type_module_use (module);
	themus_properties_view_register_type (module);

	/* Passing a nonexistent theme URI previously dereferenced NULL theme. */
	view = themus_properties_view_new ("file:///nonexistent/missing.theme");
	g_assert_nonnull (view);
	g_object_ref_sink (view);
	gtk_widget_destroy (view);
	g_object_unref (view);

	g_type_module_unuse (module);
}

static void
setup_vfs_env (const char *folder)
{
	g_autofree char *mod_dir = g_build_filename (folder, "vfs-modules", NULL);
	g_autofree char *cfg_dir = g_build_filename (folder, "vfs-conf", NULL);
	const char *orig_mod = g_getenv ("GNOME_VFS_MODULE_PATH");
	const char *orig_cfg = g_getenv ("GNOME_VFS_MODULE_CONFIG_PATH");
	g_autofree char *new_mod = NULL;
	g_autofree char *new_cfg = NULL;
	g_autofree char *dst = NULL;
	g_autofree char *contents = NULL;
	g_autoptr (GError) err = NULL;

	g_assert_cmpint (g_mkdir_with_parents (mod_dir, 0755), ==, 0);
	g_assert_cmpint (g_mkdir_with_parents (cfg_dir, 0755), ==, 0);

	/* Symlink build-tree VFS modules (and base gnome-vfs modules) into mod_dir. */
	if (orig_mod != NULL && orig_mod[0] != '\0') {
		GDir *d = g_dir_open (orig_mod, 0, NULL);
		if (d != NULL) {
			const char *name;
			while ((name = g_dir_read_name (d)) != NULL) {
				if (g_str_has_suffix (name, ".so")) {
					g_autofree char *src = g_build_filename (orig_mod, name, NULL);
					g_autofree char *link_dst = g_build_filename (mod_dir, name, NULL);
					g_assert_cmpint (symlink (src, link_dst), ==, 0);
				}
			}
			g_dir_close (d);
		}
	}
	dst = g_build_filename (mod_dir, "libfont-method.so", NULL);
	g_assert_cmpint (symlink (font_method_so, dst), ==, 0);
	g_clear_pointer (&dst, g_free);

	dst = g_build_filename (mod_dir, "libtheme-method.so", NULL);
	g_assert_cmpint (symlink (theme_method_so, dst), ==, 0);
	g_clear_pointer (&dst, g_free);

	/* Copy module config files into cfg_dir, along with base default-modules.conf. */
	g_assert_true (g_file_get_contents (font_conf_src, &contents, NULL, &err));
	g_assert_no_error (err);
	dst = g_build_filename (cfg_dir, "font-method.conf", NULL);
	g_assert_true (g_file_set_contents (dst, contents, -1, &err));
	g_assert_no_error (err);
	g_clear_pointer (&contents, g_free);
	g_clear_pointer (&dst, g_free);

	g_assert_true (g_file_get_contents (theme_conf_src, &contents, NULL, &err));
	g_assert_no_error (err);
	dst = g_build_filename (cfg_dir, "theme-method.conf", NULL);
	g_assert_true (g_file_set_contents (dst, contents, -1, &err));
	g_assert_no_error (err);
	g_clear_pointer (&contents, g_free);
	g_clear_pointer (&dst, g_free);

	if (orig_cfg != NULL && orig_cfg[0] != '\0') {
		g_autofree char *orig_default = g_build_filename (orig_cfg, "default-modules.conf", NULL);
		if (g_file_test (orig_default, G_FILE_TEST_EXISTS)) {
			g_assert_true (g_file_get_contents (orig_default, &contents, NULL, &err));
			g_assert_no_error (err);
			dst = g_build_filename (cfg_dir, "default-modules.conf", NULL);
			g_assert_true (g_file_set_contents (dst, contents, -1, &err));
			g_assert_no_error (err);
			g_clear_pointer (&contents, g_free);
			g_clear_pointer (&dst, g_free);
		}
	}

	new_mod = orig_mod && orig_mod[0] ? g_strconcat (mod_dir, ":", orig_mod, NULL) : g_strdup (mod_dir);
	new_cfg = g_strdup (cfg_dir);
	g_setenv ("GNOME_VFS_MODULE_PATH", new_mod, TRUE);
	g_setenv ("GNOME_VFS_MODULE_CONFIG_PATH", new_cfg, TRUE);
}

int
main (int argc, char **argv)
{
	const char *folder = g_getenv ("TEST_FOLDER");
	int status;

	g_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, ==, 6);
	g_assert_nonnull (folder);

	thumbnailer_bin = g_canonicalize_filename (argv[1], NULL);
	font_method_so = g_canonicalize_filename (argv[2], NULL);
	theme_method_so = g_canonicalize_filename (argv[3], NULL);
	font_conf_src = argv[4];
	theme_conf_src = argv[5];

	fake_home = g_build_filename (folder, "home", NULL);
	g_assert_cmpint (g_mkdir_with_parents (fake_home, 0755), ==, 0);
	g_setenv ("HOME", fake_home, TRUE);

	/* Give Fontconfig a private directory with 3 fonts (odd count so 3 * sizeof(void*)
	 * fills a 24-byte glibc chunk right up to the next chunk header, exposing any
	 * missing NULL terminator in font_names during g_strfreev()). */
	{
		g_autofree char *font_dir = g_build_filename (folder, "fc-fonts", NULL);
		g_autofree char *fc_cache = g_build_filename (folder, "fc-cache", NULL);
		g_autofree char *fc_conf = g_build_filename (folder, "fonts.conf", NULL);
		g_autofree char *conf_xml = NULL;
		g_autoptr (GError) err = NULL;
		GPtrArray *fonts = g_ptr_array_new_with_free_func (g_free);
		guint i;

		g_assert_cmpint (g_mkdir_with_parents (font_dir, 0755), ==, 0);
		g_assert_cmpint (g_mkdir_with_parents (fc_cache, 0755), ==, 0);
		collect_system_fonts ("/usr/share/fonts", fonts, 3);
		g_assert_cmpuint (fonts->len, ==, 3);
		for (i = 0; i < fonts->len; i++) {
			const char *src = g_ptr_array_index (fonts, i);
			g_autofree char *base = g_path_get_basename (src);
			g_autofree char *dst = g_build_filename (font_dir, base, NULL);
			g_assert_cmpint (symlink (src, dst), ==, 0);
		}
		g_ptr_array_unref (fonts);

		conf_xml = g_strdup_printf (
			"<?xml version=\"1.0\"?>\n"
			"<fontconfig>\n"
			"  <dir>%s</dir>\n"
			"  <cachedir>%s</cachedir>\n"
			"</fontconfig>\n",
			font_dir, fc_cache);
		g_assert_true (g_file_set_contents (fc_conf, conf_xml, -1, &err));
		g_assert_no_error (err);
		g_setenv ("FONTCONFIG_FILE", fc_conf, TRUE);
	}

	setup_vfs_env (folder);

	gtk_init (&argc, &argv);
	g_assert_true (gnome_vfs_init ());

	g_test_add_func ("/vfs-methods/font-method", test_font_method_vfs);
	g_test_add_func ("/vfs-methods/font-thumbnailer", test_font_thumbnailer);
	g_test_add_func ("/vfs-methods/theme-method", test_theme_method_vfs);
	g_test_add_func ("/vfs-methods/themus-properties-view-null-theme", test_themus_properties_view_null_theme);
	status = g_test_run ();

	gnome_vfs_shutdown ();
	g_free (thumbnailer_bin);
	g_free (font_method_so);
	g_free (theme_method_so);
	g_free (fake_home);
	return status;
}
