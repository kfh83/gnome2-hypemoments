#include <gmodule.h>
#include <gtk/gtk.h>
#include <libnautilus-extension/nautilus-extension-types.h>
#include <libnautilus-extension/nautilus-file-info.h>
#include <libnautilus-extension/nautilus-menu-provider.h>

/* Minimal GTypeModule loader mirroring Nautilus's extension loader */
typedef struct {
	GTypeModule parent;
	char       *path;
	GModule    *library;
	void      (*initialize) (GTypeModule *module);
	void      (*shutdown)   (void);
	void      (*list_types) (const GType **types, int *num_types);
} TestModule;

typedef struct {
	GTypeModuleClass parent_class;
} TestModuleClass;

static GType test_module_get_type (void);
G_DEFINE_TYPE (TestModule, test_module, G_TYPE_TYPE_MODULE)

static gboolean
test_module_load (GTypeModule *gmodule)
{
	TestModule *m = (TestModule *) gmodule;
	m->library = g_module_open (m->path, G_MODULE_BIND_LAZY | G_MODULE_BIND_LOCAL);
	if (m->library == NULL) {
		g_warning ("g_module_open failed: %s", g_module_error ());
		return FALSE;
	}
	if (!g_module_symbol (m->library, "nautilus_module_initialize", (gpointer *) &m->initialize) ||
	    !g_module_symbol (m->library, "nautilus_module_shutdown", (gpointer *) &m->shutdown) ||
	    !g_module_symbol (m->library, "nautilus_module_list_types", (gpointer *) &m->list_types)) {
		g_module_close (m->library);
		m->library = NULL;
		return FALSE;
	}
	m->initialize (gmodule);
	return TRUE;
}

static void
test_module_unload (GTypeModule *gmodule)
{
	TestModule *m = (TestModule *) gmodule;
	if (m->shutdown != NULL)
		m->shutdown ();
	if (m->library != NULL) {
		g_module_close (m->library);
		m->library = NULL;
	}
}

static void
test_module_init (TestModule *m)
{
}

static void
test_module_class_init (TestModuleClass *klass)
{
	GTypeModuleClass *tm = G_TYPE_MODULE_CLASS (klass);
	tm->load = test_module_load;
	tm->unload = test_module_unload;
}

/* Mock NautilusFileInfo */
typedef struct {
	GObject  parent;
	char    *uri;
	gboolean is_dir;
} FakeFileInfo;

typedef struct {
	GObjectClass parent_class;
} FakeFileInfoClass;

static void fake_file_info_iface_init (NautilusFileInfoIface *iface);
static GType fake_file_info_get_type (void);

G_DEFINE_TYPE_WITH_CODE (FakeFileInfo, fake_file_info, G_TYPE_OBJECT,
			 G_IMPLEMENT_INTERFACE (NAUTILUS_TYPE_FILE_INFO, fake_file_info_iface_init))

static char *
fake_get_uri (NautilusFileInfo *file)
{
	return g_strdup (((FakeFileInfo *) file)->uri);
}

static gboolean
fake_is_directory (NautilusFileInfo *file)
{
	return ((FakeFileInfo *) file)->is_dir;
}

static void
fake_file_info_iface_init (NautilusFileInfoIface *iface)
{
	iface->get_uri = fake_get_uri;
	iface->is_directory = fake_is_directory;
}

static void
fake_file_info_finalize (GObject *obj)
{
	FakeFileInfo *f = (FakeFileInfo *) obj;
	g_free (f->uri);
	G_OBJECT_CLASS (fake_file_info_parent_class)->finalize (obj);
}

static void
fake_file_info_init (FakeFileInfo *f)
{
}

static void
fake_file_info_class_init (FakeFileInfoClass *klass)
{
	G_OBJECT_CLASS (klass)->finalize = fake_file_info_finalize;
}

static NautilusFileInfo *
fake_file_new (const char *uri, gboolean is_dir)
{
	FakeFileInfo *f = g_object_new (fake_file_info_get_type (), NULL);
	f->uri = g_strdup (uri);
	f->is_dir = is_dir;
	return NAUTILUS_FILE_INFO (f);
}

static const char *g_module_path = NULL;
static GObject *g_provider = NULL;

static void
test_background_and_file_items (void)
{
	GtkWidget *win = gtk_window_new (GTK_WINDOW_TOPLEVEL);
	NautilusMenuProvider *provider = NAUTILUS_MENU_PROVIDER (g_provider);
	NautilusFileInfo *f_local, *f_desktop, *f_sftp, *f_ssh, *f_other, *f_reg;
	GList *items, *files;
	char *name = NULL;
	char *label = NULL;

	f_local   = fake_file_new ("file:///tmp", TRUE);
	f_desktop = fake_file_new ("x-nautilus-desktop:///", TRUE);
	f_sftp    = fake_file_new ("sftp://user@example.com/srv/app", TRUE);
	f_ssh     = fake_file_new ("ssh://example.com/home/user", TRUE);
	f_other   = fake_file_new ("trash:///", TRUE);
	f_reg     = fake_file_new ("file:///tmp/notes.txt", FALSE);

	/* Local background -> Open In _Terminal, holds ref on file_info until freed */
	items = nautilus_menu_provider_get_background_items (provider, win, f_local);
	g_assert_cmpuint (g_list_length (items), ==, 1);
	g_object_get (items->data, "name", &name, "label", &label, NULL);
	g_assert_cmpstr (name, ==, "NautilusOpenTerminal::open_terminal");
	g_assert_cmpstr (label, ==, "Open In _Terminal");
	g_free (name);
	g_free (label);
	g_assert_cmpuint (G_OBJECT (f_local)->ref_count, ==, 2);
	g_list_free_full (items, g_object_unref);
	g_assert_cmpuint (G_OBJECT (f_local)->ref_count, ==, 1);

	/* Desktop background -> Open _Terminal */
	items = nautilus_menu_provider_get_background_items (provider, win, f_desktop);
	g_assert_cmpuint (g_list_length (items), ==, 1);
	g_object_get (items->data, "label", &label, NULL);
	g_assert_cmpstr (label, ==, "Open _Terminal");
	g_free (label);
	g_list_free_full (items, g_object_unref);

	/* SFTP and SSH backgrounds -> Open In _Terminal */
	items = nautilus_menu_provider_get_background_items (provider, win, f_sftp);
	g_assert_cmpuint (g_list_length (items), ==, 1);
	g_list_free_full (items, g_object_unref);

	items = nautilus_menu_provider_get_background_items (provider, win, f_ssh);
	g_assert_cmpuint (g_list_length (items), ==, 1);
	g_list_free_full (items, g_object_unref);

	/* Non-terminal URI (trash:///) -> NULL */
	items = nautilus_menu_provider_get_background_items (provider, win, f_other);
	g_assert_null (items);

	/* File items: single directory -> 1 item; regular file -> NULL; multiple dirs -> NULL */
	files = g_list_append (NULL, f_local);
	items = nautilus_menu_provider_get_file_items (provider, win, files);
	g_assert_cmpuint (g_list_length (items), ==, 1);
	g_list_free_full (items, g_object_unref);
	g_list_free (files);

	files = g_list_append (NULL, f_reg);
	items = nautilus_menu_provider_get_file_items (provider, win, files);
	g_assert_null (items);
	g_list_free (files);

	files = g_list_append (g_list_append (NULL, f_local), f_sftp);
	items = nautilus_menu_provider_get_file_items (provider, win, files);
	g_assert_null (items);
	g_list_free (files);

	g_object_unref (f_local);
	g_object_unref (f_desktop);
	g_object_unref (f_sftp);
	g_object_unref (f_ssh);
	g_object_unref (f_other);
	g_object_unref (f_reg);
	gtk_widget_destroy (win);
}

int
main (int argc, char **argv)
{
	TestModule *mod;
	const GType *types = NULL;
	int num_types = 0;
	int ret;

	gtk_test_init (&argc, &argv, NULL);
	g_assert_cmpint (argc, >=, 2);
	g_module_path = argv[1];

	mod = g_object_new (test_module_get_type (), NULL);
	mod->path = g_strdup (g_module_path);
	g_assert_true (g_type_module_use (G_TYPE_MODULE (mod)));
	mod->list_types (&types, &num_types);
	g_assert_cmpint (num_types, ==, 1);

	g_provider = g_object_new (types[0], NULL);
	g_assert_true (NAUTILUS_IS_MENU_PROVIDER (g_provider));

	g_test_add_func ("/nautilus-open-terminal/menu-items", test_background_and_file_items);
	ret = g_test_run ();

	g_object_unref (g_provider);
	g_type_module_unuse (G_TYPE_MODULE (mod));
	return ret;
}
