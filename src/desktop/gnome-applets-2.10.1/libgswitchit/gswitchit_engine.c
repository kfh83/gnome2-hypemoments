/*
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Library General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

#include <config.h>

#include "gswitchit_engine.h"

#include <gdk/gdkx.h>

XklEngine *
GSwitchItGetEngine (void)
{
	/* Each call of xkl_engine_get_instance adds a reference, so it is called once. */
	static XklEngine *engine = NULL;

	if (engine == NULL)
		engine = xkl_engine_get_instance (GDK_DISPLAY_XDISPLAY (gdk_display_get_default ()));
	return engine;
}

XklConfigRegistry *
GSwitchItGetRegistry (void)
{
	static XklConfigRegistry *registry = NULL;
	static gboolean loaded = FALSE;

	if (registry == NULL)
		registry = xkl_config_registry_get_instance (GSwitchItGetEngine ());
	if (!loaded)
		loaded = xkl_config_registry_load (registry, FALSE);
	return loaded ? registry : NULL;
}
