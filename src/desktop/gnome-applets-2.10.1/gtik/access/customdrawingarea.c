/*
 * Copyright 2002 Sun Microsystems Inc.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Street #330, Boston, MA 02111-1307, USA.
 *
 */

#include "customdrawingarea.h"

G_DEFINE_TYPE (CustomDrawingArea, custom_drawing_area, GTK_TYPE_DRAWING_AREA)

static void
custom_drawing_area_init (CustomDrawingArea *area)
{
}

static void
custom_drawing_area_class_init (CustomDrawingAreaClass *klass)
{
}

CustomDrawingArea *
custom_drawing_area_new (void)
{
	CustomDrawingArea *custom_draw_area;

	custom_draw_area = g_object_new (CUSTOM_TYPE_DRAWING_AREA, NULL);
	return CUSTOM_DRAWING_AREA (custom_draw_area);
}
