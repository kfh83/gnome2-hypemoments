/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

#include <dlfcn.h>
#include <stdio.h>
#include <gtk/gtk.h>

typedef void (*GnomeAccessibilityModuleInitFn) (void);
typedef void (*GnomeAccessibilityModuleShutdownFn) (void);

int
main (int argc, char **argv)
{
	void *handle;
	GnomeAccessibilityModuleInitFn init_fn;
	GnomeAccessibilityModuleShutdownFn shutdown_fn;
	void *gtk_init_fn;

	gtk_init (&argc, &argv);
	g_assert (argc >= 2);

	handle = dlopen (argv[1], RTLD_NOW | RTLD_LOCAL);
	if (!handle) {
		fprintf (stderr, "dlopen(%s) failed: %s\n", argv[1], dlerror ());
		return 1;
	}

	gtk_init_fn = dlsym (handle, "gtk_module_init");
	init_fn = (GnomeAccessibilityModuleInitFn) dlsym (handle, "gnome_accessibility_module_init");
	shutdown_fn = (GnomeAccessibilityModuleShutdownFn) dlsym (handle, "gnome_accessibility_module_shutdown");
	g_assert (gtk_init_fn != NULL);
	g_assert (init_fn != NULL);
	g_assert (shutdown_fn != NULL);

	/* Invoke module init and verify Bonobo/PanelApplet ATK factories register */
	init_fn ();
	g_assert (g_type_from_name ("BonoboPlugAtkObjectFactory") != G_TYPE_INVALID);
	g_assert (g_type_from_name ("BonoboSocketAtkObjectFactory") != G_TYPE_INVALID);
	g_assert (g_type_from_name ("PanelAppletAtkObjectFactory") != G_TYPE_INVALID);
	shutdown_fn ();

	dlclose (handle);
	printf ("libgail-gnome test-port: OK\n");
	return 0;
}
