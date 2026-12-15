#include <config.h>
#include <dlfcn.h>
#include <string.h>
#include <sys/wait.h>
#include <glib.h>
#include <gtk/gtk.h>
#include <glade/glade.h>
#include <gnome-compat/svg-pixbuf.h>
#include "ve-config.h"
#include "md5.h"

static void
test_md5_zeroes_context (void)
{
	struct GdmMD5Context ctx;
	unsigned char digest[16];
	const unsigned char expected[16] = {
		0x90, 0x01, 0x50, 0x98, 0x3c, 0xd2, 0x4f, 0xb0,
		0xd6, 0x96, 0x3f, 0x7d, 0x28, 0xe1, 0x7f, 0x72
	};
	const unsigned char *raw;
	size_t i;

	gdm_md5_init (&ctx);
	gdm_md5_update (&ctx, (const unsigned char *) "abc", 3);
	gdm_md5_final (digest, &ctx);

	g_assert (memcmp (digest, expected, sizeof (expected)) == 0);

	raw = (const unsigned char *) &ctx;
	for (i = 0; i < sizeof (ctx); i++) {
		g_assert (raw[i] == 0);
	}
}

static void
test_config_and_service (const char *gdm_conf_path, const char *service_path)
{
	VeConfig *cfg;
	char *val;
	char *contents = NULL;
	gsize len = 0;
	GError *err = NULL;

	cfg = ve_config_new (gdm_conf_path);
	g_assert (cfg != NULL);

	val = ve_config_get_string (cfg, "daemon/StandardXServer");
	g_assert (val != NULL && val[0] == '/');
	g_free (val);

	val = ve_config_get_string (cfg, "servers/0");
	g_assert (val != NULL && strcmp (val, "Standard") == 0);
	g_free (val);

	ve_config_destroy (cfg);

	g_assert (g_file_get_contents (service_path, &contents, &len, &err));
	g_assert (err == NULL);
	g_assert (strstr (contents, "ExecStart=") != NULL);
	g_assert (strstr (contents, "--nodaemon") != NULL);
	g_assert (strstr (contents, "Alias=display-manager.service") != NULL);
	g_free (contents);
}

static void
test_gdm_binary_version (const char *gdm_binary_path)
{
	char *argv[] = { (char *) gdm_binary_path, "--version", NULL };
	char *stdout_buf = NULL;
	char *stderr_buf = NULL;
	int status = 0;
	GError *err = NULL;

	g_assert (g_spawn_sync (NULL, argv, NULL, 0, NULL, NULL,
				&stdout_buf, &stderr_buf, &status, &err));
	g_assert (err == NULL);
	g_assert (WIFEXITED (status) && WEXITSTATUS (status) == 0);
	g_assert (stdout_buf != NULL && strstr (stdout_buf, VERSION) != NULL);

	g_free (stdout_buf);
	g_free (stderr_buf);
}

static void
test_svg_themes (const char *src_root)
{
	const char *themes[] = { "circles", "happygnome", "happygnome-list" };
	size_t i;

	for (i = 0; i < G_N_ELEMENTS (themes); i++) {
		char *path = g_build_filename (src_root, "gui", "greeter", "themes",
					       themes[i], "background.svg", NULL);
		GError *err = NULL;
		GdkPixbuf *pb = gnome_compat_svg_load (path, &err);
		g_assert (err == NULL);
		g_assert (pb != NULL);
		g_assert (gdk_pixbuf_get_width (pb) > 0);
		g_assert (gdk_pixbuf_get_height (pb) > 0);
		g_object_unref (pb);
		g_free (path);
	}
}

static void
test_glade_files (const char *src_root)
{
	const struct {
		const char *file;
		const char *widget;
	} cases[] = {
		{ "gdmsetup.glade", "setup_dialog" },
		{ "gdmchooser.glade", "gdmchooser_main" },
		{ "gdmphotosetup.glade", "face_dialog" },
	};
	size_t i;

	for (i = 0; i < G_N_ELEMENTS (cases); i++) {
		char *path = g_build_filename (src_root, "gui", cases[i].file, NULL);
		GladeXML *xml = glade_xml_new (path, NULL, NULL);
		GtkWidget *w;
		g_assert (xml != NULL);
		w = glade_xml_get_widget (xml, cases[i].widget);
		g_assert (w != NULL);
		gtk_widget_destroy (w);
		g_object_unref (xml);
		g_free (path);
	}
}

static void
test_gtk_modules (const char *keymouse_path, const char *dwellmouse_path)
{
	const char *mods[2] = { keymouse_path, dwellmouse_path };
	size_t i;

	for (i = 0; i < 2; i++) {
		void *handle = dlopen (mods[i], RTLD_NOW | RTLD_LOCAL);
		void *sym;
		g_assert (handle != NULL);
		sym = dlsym (handle, "gtk_module_init");
		g_assert (sym != NULL);
		dlclose (handle);
	}
}

int
main (int argc, char *argv[])
{
	g_assert (argc == 7);

	gtk_init (&argc, &argv);

	test_md5_zeroes_context ();
	test_config_and_service (argv[1], argv[2]);
	test_gdm_binary_version (argv[3]);
	test_svg_themes (argv[4]);
	test_glade_files (argv[4]);
	test_gtk_modules (argv[5], argv[6]);

	return 0;
}
