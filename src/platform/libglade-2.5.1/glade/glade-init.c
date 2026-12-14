/* -*- Mode: C; c-basic-offset: 4 -*-
 * libglade - a library for building interfaces from XML files at runtime
 * Copyright (C) 1998-2002  James Henstridge <james@daa.com.au>
 *
 * glade-init.c: initialisation functions for libglade
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the 
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA  02111-1307, USA.
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <string.h>
#include <glib.h>
#include <gmodule.h>

#include "glade-init.h"
#include "glade-build.h"
#include "glade-private.h"

#ifdef DEBUG
guint _glade_debug_flags = 0;
static const  GDebugKey libglade_debug_keys[] = {
    { "parser", GLADE_DEBUG_PARSER },
    { "build",  GLADE_DEBUG_BUILD },
};
static const guint libglade_ndebug_keys = G_N_ELEMENTS(libglade_debug_keys);
#endif


void _glade_init_gtk_widgets (void);

/**
 * glade_init:
 * 
 * It used to be necessary to call glade_init() before creating
 * GladeXML objects.  This is now no longer the case, as libglade will
 * be initialised on demand now.  Calling glade_init() manually will
 * not cause any problems though.
 */
void
glade_init(void)
{
    static gboolean initialised = FALSE;
#ifdef DEBUG
    const gchar *env_string;
#endif

    if (initialised) return;
    initialised = TRUE;
    _glade_init_gtk_widgets();

#ifdef DEBUG
    env_string = g_getenv("LIBGLADE_DEBUG");
    if (env_string != NULL) {
	_glade_debug_flags = g_parse_debug_string (env_string,
						   libglade_debug_keys,
						   libglade_ndebug_keys);
	env_string = NULL;
    }
#endif

}

gchar *
glade_module_check_version(gint version)
{
  if (version != GLADE_MODULE_API_VERSION)
    return "Wrong plugin API version";
  else
    return NULL;
}

static GPtrArray *loaded_packages = NULL;

static gchar **
get_module_path (void)
{
    const gchar *module_path_env = g_getenv ("LIBGLADE_MODULE_PATH");
    const gchar *exe_prefix = g_getenv("LIBGLADE_EXE_PREFIX");
    GPtrArray *result;
    gchar **folders;
    gchar *module_path;
    guint i;
    gchar *default_dir;
    
    if (exe_prefix)
	default_dir = g_build_filename (exe_prefix, "lib", "libglade", "2.0", NULL);
    else
	default_dir = g_build_filename (GLADE_LIBDIR, "libglade", "2.0", NULL);
    
    module_path = g_strconcat (module_path_env ? module_path_env : "",
			       module_path_env ? G_SEARCHPATH_SEPARATOR_S : "",
			       default_dir, NULL);
    
    /* an empty entry would name the current folder */
    result = g_ptr_array_new ();
    folders = g_strsplit (module_path, G_SEARCHPATH_SEPARATOR_S, -1);
    for (i = 0; folders[i]; i++) {
	gchar *folder = g_strstrip (folders[i]);

	if (folder[0] == '~' && G_IS_DIR_SEPARATOR (folder[1]))
	    g_ptr_array_add (result, g_build_filename (g_get_home_dir (),
						       folder + 2, NULL));
	else if (folder[0] != '\0')
	    g_ptr_array_add (result, g_strdup (folder));
    }
    g_ptr_array_add (result, NULL);
    g_strfreev (folders);
    
    g_free (default_dir);
    g_free (module_path);
    
    return (gchar **) g_ptr_array_free (result, FALSE);
}

static GModule *
find_module (gchar      **module_path,
	     const gchar *name)
{
    GModule *module;
    gchar *file_name, *module_name;
    gint i;
    
    if (g_path_is_absolute (name))
	return g_module_open (name, G_MODULE_BIND_LAZY);

    if (g_str_has_prefix (name, "lib"))
	file_name = g_strdup (name);
    else
	file_name = g_strdup_printf ("lib%s." G_MODULE_SUFFIX, name);
    
    for (i = 0; module_path[i]; i++) {
	module_name = g_build_filename (module_path[i], file_name, NULL);
	
	if (g_file_test (module_name, G_FILE_TEST_EXISTS)) {
	    module = g_module_open (module_name, G_MODULE_BIND_LAZY);
	    g_free (module_name);
	    g_free (file_name);
	    return module;
	}
	
	g_free (module_name);
    }
    
    /* As last resort, try loading without an absolute path (using system
     * library path)
     */
    module = g_module_open (file_name, G_MODULE_BIND_LAZY);
    g_free (file_name);
    
    return module;
}

/**
 * glade_require:
 * @library: the required library
 *
 * Ensure that a required library is available.  If it is not already
 * available, libglade will attempt to dynamically load a module that
 * contains the handlers for that library.
 */

void
glade_require(const gchar *library)
{
    gboolean already_loaded = FALSE;
    GModule *module;
    void (* init_func)(void);
    static char **module_path = NULL;

    /* a call to glade_init here to make sure libglade is initialised */
    glade_init();

    if (loaded_packages) {
	guint i;

	for (i = 0; i < loaded_packages->len; i++)
	    if (!strcmp(library, g_ptr_array_index(loaded_packages, i))) {
		already_loaded = TRUE;
		break;
	    }
    }

    if (already_loaded)
	return;

    if (!module_path)
	module_path = get_module_path ();

    module = find_module (module_path, library);

    if (!module) {
	g_warning("Could not load support for `%s': %s", library,
		  g_module_error());
	return;
    }

    if (!g_module_symbol(module, "glade_module_register_widgets",
			 (gpointer)&init_func)) {
	g_warning("could not find `%s' init function: %s", library,
		  g_module_error());
	g_module_close(module);
	return;
    }

    init_func();
    g_module_make_resident(module);
}

/**
 * glade_provide:
 * @library: the provided library
 *
 * This function should be called by a module to assert that it
 * provides wrappers for a particular library.  This should be called
 * by the register_widgets() function of a libglade module so that it
 * isn't loaded twice, for instance.
 */

void
glade_provide(const gchar *library)
{
    gboolean already_loaded = FALSE;
    guint i;

    if (!loaded_packages)
	loaded_packages = g_ptr_array_new();

    for (i = 0; i < loaded_packages->len; i++)
	if (!strcmp(library, g_ptr_array_index(loaded_packages, i))) {
	    already_loaded = TRUE;
	    break;
	}

    if (!already_loaded)
	g_ptr_array_add(loaded_packages, g_strdup(library));
}

/**
 * GLADE_MODULE_CHECK_INIT:
 *
 * This macro will insert a suitable version check function into a
 * libglade loadable module.
 */
