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

#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>
#include <gtk/gtkwidget.h>
#include <sys/types.h>
#include <libgail-util/gailmisc.h>
#include <atk/atkobject.h>

#include "accessibledrawingarea.h"
#include "customdrawingarea.h"

static void accessible_drawing_area_class_init       (gpointer klass, gpointer data);

static gint accessible_drawing_area_get_n_children   (AtkObject *obj);

static void accessible_drawing_area_real_initialize  (AtkObject *obj, gpointer data);

static void atk_text_interface_init                  (gpointer iface, gpointer data);

/* AtkText Interfaces */
static gchar* accessible_drawing_area_get_text (AtkText *text,
						      gint    start_pos,
						      gint    end_pos);
static gchar* accessible_drawing_area_get_text_before_offset (AtkText *text,
						      gint offset,
						      AtkTextBoundary bound_type,
						      gint *start_offset,
						      gint *end_offset);
static gchar* accessible_drawing_area_get_text_after_offset (AtkText *text,
						      gint offset,
						      AtkTextBoundary bound_type,
						      gint *start_offset,
						      gint *end_offset);
static gchar* accessible_drawing_area_get_text_at_offset (AtkText *text,
						      gint offset,
						      AtkTextBoundary boundary_type,
						      gint *start_offset,
						      gint *end_offset);
static gint accessible_drawing_area_get_character_count (AtkText *text);
static gunichar accessible_drawing_area_get_character_at_offset (AtkText *text,
						      gint offset);

static gpointer parent_class = NULL;

#define TEXT_UTIL "gtik-text-util"

GType
accessible_drawing_area_get_type (void)
{
	static GType type = 0;

	if (!type)
	{
		static GTypeInfo tinfo =
		{
			0, /* class size */
			(GBaseInitFunc) NULL, /* base init */
			(GBaseFinalizeFunc) NULL, /* base finalize */
			accessible_drawing_area_class_init, /* class init */
			(GClassFinalizeFunc) NULL, /* class finalize */
			NULL, /* class data */
			0, /* instance size */
			0, /* nb preallocs */
			(GInstanceInitFunc)NULL, /* instance init */
			NULL /* value table */
		};

		static const GInterfaceInfo atk_text_info =
		{
			atk_text_interface_init,
			(GInterfaceFinalizeFunc) NULL,
			NULL
		};

		/*
		 * Figure out the size of the class and instance
		 * we are deriving from
		 */
		AtkObjectFactory *factory;
		GType derived_type;
		GTypeQuery query;
		GType derived_atk_type;

		derived_type = g_type_parent (CUSTOM_TYPE_DRAWING_AREA);
		factory = atk_registry_get_factory (atk_get_default_registry(),
					 derived_type);
		derived_atk_type = atk_object_factory_get_accessible_type (factory);
		g_type_query (derived_atk_type, &query);
		tinfo.class_size = query.class_size;
		tinfo.instance_size = query.instance_size;

		type = g_type_register_static (derived_atk_type,
					 "AccessibleDrawingArea", &tinfo, 0);

		g_type_add_interface_static (type, ATK_TYPE_TEXT, &atk_text_info);

	}
	
	return type;
}

static void
accessible_drawing_area_class_init (gpointer klass, gpointer data)
{
	AtkObjectClass *class = ATK_OBJECT_CLASS (klass);

	g_return_if_fail (class != NULL);
	parent_class = g_type_class_peek_parent (klass);

	class->get_n_children = accessible_drawing_area_get_n_children;
	class->initialize = accessible_drawing_area_real_initialize;
}

static void
accessible_drawing_area_real_initialize (AtkObject         *obj,
				gpointer         data)
{
	CustomDrawingArea *custom_draw_area;
	GtkAccessible *accessible;

	g_return_if_fail (obj != NULL);

	ATK_OBJECT_CLASS (parent_class)->initialize (obj, data);

	custom_draw_area = CUSTOM_DRAWING_AREA(data);
	g_return_if_fail (custom_draw_area != NULL);

	accessible = GTK_ACCESSIBLE (obj);
	g_return_if_fail (accessible != NULL);
	accessible->widget = GTK_WIDGET (custom_draw_area);

	g_object_set_data_full (G_OBJECT (obj), TEXT_UTIL, gail_text_util_new (), g_object_unref);
}

AtkObject *
accessible_drawing_area_new (GtkWidget *widget)
{
	GObject *object;
	AtkObject *accessible;

	object = g_object_new (ACCESSIBLE_TYPE_DRAWING_AREA, NULL);
	g_return_val_if_fail (object != NULL, NULL);

	accessible = ATK_OBJECT (object);
	atk_object_initialize (accessible, widget);

	accessible->role = ATK_ROLE_DRAWING_AREA;

	return accessible;
}

/*
 * Report the number of children as 0
 */
static gint
accessible_drawing_area_get_n_children (AtkObject* obj)
{
	return 0;
}

/* The text as it is now */
static GailTextUtil *
get_text_util (AtkText *text)
{
	GailTextUtil *util = g_object_get_data (G_OBJECT (text), TEXT_UTIL);
	gchar *text_string = gtik_get_text ();

	gail_text_util_text_setup (util, text_string);
	g_free (text_string);
	return util;
}

static gchar*
accessible_drawing_area_get_text (AtkText         *text,
				gint         start_pos,
				gint         end_pos)
{
	return gail_text_util_get_substring (get_text_util (text),
				start_pos, end_pos);
}

static gchar*
accessible_drawing_area_get_text_before_offset(AtkText         *text,
				gint            offset,
				AtkTextBoundary boundary_type,
				gint            *start_offset,
				gint            *end_offset)
{
	return gail_text_util_get_text (get_text_util (text),
				NULL, GAIL_BEFORE_OFFSET,
				boundary_type, offset,
				start_offset, end_offset);
}

static gchar*
accessible_drawing_area_get_text_after_offset (AtkText         *text,
				gint            offset,
				AtkTextBoundary boundary_type,
				gint            *start_offset,
				gint            *end_offset)
{
	return gail_text_util_get_text (get_text_util (text),
				NULL, GAIL_AFTER_OFFSET,
				boundary_type, offset,
				start_offset, end_offset);
}

static gchar*
accessible_drawing_area_get_text_at_offset (AtkText         *text,
				gint            offset,
				AtkTextBoundary boundary_type,
				gint            *start_offset,
				gint            *end_offset)
{
	return gail_text_util_get_text (get_text_util (text),
				NULL, GAIL_AT_OFFSET,
				boundary_type, offset,
				start_offset, end_offset);
}

static gint
accessible_drawing_area_get_character_count (AtkText         *text)
{
	gchar *text_string;
	gint len;

	text_string = gtik_get_text ();
	len = g_utf8_strlen (text_string, -1);
	g_free (text_string);
	
	return len;
}

static gunichar
accessible_drawing_area_get_character_at_offset (AtkText         *text,
				gint         offset)
{
	gchar *text_string;
	gchar *index;
	gunichar c;

	text_string = gtik_get_text ();
	index = offset >= 0 && offset < g_utf8_strlen (text_string, -1)
		? g_utf8_offset_to_pointer (text_string, offset) : NULL;
	c = index ? g_utf8_get_char (index) : 0;
	g_free (text_string);

	return c;
}

static void
atk_text_interface_init (gpointer data, gpointer unused)
{
	AtkTextIface *iface = data;

	iface->get_text = accessible_drawing_area_get_text;
	iface->get_text_before_offset = accessible_drawing_area_get_text_before_offset;
	iface->get_text_after_offset = accessible_drawing_area_get_text_after_offset;
	iface->get_text_at_offset = accessible_drawing_area_get_text_at_offset;
	iface->get_character_count = accessible_drawing_area_get_character_count;
	iface->get_character_at_offset = accessible_drawing_area_get_character_at_offset;
}
