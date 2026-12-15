/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */

#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#include <cspi/spi.h>
#include <libspi/libspi.h>
#include <login-helper/login-helper.h>

static void
dummy_event_cb (const AccessibleEvent *event, void *user_data)
{
	(void) event;
	(void) user_data;
}

static void
check_module (const char *path, const char *sym)
{
	void *handle = dlopen (path, RTLD_NOW | RTLD_LOCAL);
	if (!handle) {
		fprintf (stderr, "dlopen(%s) failed: %s\n", path, dlerror ());
		g_assert_not_reached ();
	}
	if (sym) {
		void *ptr = dlsym (handle, sym);
		g_assert (ptr != NULL);
	}
	dlclose (handle);
}

int
main (int argc, char **argv)
{
	Accessible *desktop;
	AccessibleComponent *comp;
	AccessibleEventListener *listener;
	LoginHelper *lh;
	char *name;
	long int x = -1, y = -1, w = -1, h = -1;
	int ret;

	g_assert (argc >= 4);

	/* 1. Verify loadable modules have no unresolved symbols */
	check_module (argv[1], "gtk_module_init");
	check_module (argv[2], "orbit_imodule_data");
	check_module (argv[3], "orbit_imodule_data");

	/* 2. Connect to private at-spi-registryd via Bonobo/ORBit2 */
	ret = SPI_init ();
	g_assert (ret == 0);
	g_assert (SPI_getDesktopCount () == 1);

	desktop = SPI_getDesktop (0);
	g_assert (desktop != NULL);

	name = Accessible_getName (desktop);
	g_assert (name != NULL);
	g_assert (strcmp (name, "main") == 0);
	SPI_freeString (name);

	g_assert (Accessible_isComponent (desktop));
	comp = Accessible_getComponent (desktop);
	g_assert (comp != NULL);
	AccessibleComponent_getExtents (comp, &x, &y, &w, &h, SPI_COORD_TYPE_SCREEN);
	g_assert (w > 0 && h > 0);
	AccessibleComponent_unref (comp);
	Accessible_unref (desktop);

	/* 3. Register and deregister a global event listener */
	listener = SPI_createAccessibleEventListener (dummy_event_cb, NULL);
	g_assert (listener != NULL);
	g_assert (SPI_registerGlobalEventListener (listener, "focus:"));
	g_assert (SPI_deregisterGlobalEventListenerAll (listener));
	AccessibleEventListener_unref (listener);

	/* 4. Instantiate LoginHelper servant locally */
	lh = g_object_new (LOGIN_HELPER_TYPE, NULL);
	g_assert (IS_LOGIN_HELPER (lh));
	g_assert (login_helper_get_device_reqs (lh) == 0);
	g_assert (!login_helper_set_safe (lh, TRUE));
	bonobo_object_unref (BONOBO_OBJECT (lh));

	g_assert (SPI_exit () == 0);
	printf ("at-spi test-port: OK\n");
	return 0;
}
