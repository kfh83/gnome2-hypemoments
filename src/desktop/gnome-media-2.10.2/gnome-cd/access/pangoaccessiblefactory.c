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

#include <gtk/gtkbutton.h>
#include <gtk/gtkaccessible.h>
#include "pangoaccessible.h"
#include "pangoaccessiblefactory.h"

static AtkObject* pango_accessible_factory_create_accessible ( GObject     *obj);

static GType pango_accessible_factory_get_accessible_type (void);

G_DEFINE_TYPE (PangoAccessibleFactory, pango_accessible_factory, ATK_TYPE_OBJECT_FACTORY)

static void
pango_accessible_factory_init (PangoAccessibleFactory *factory)
{
}

static void 
pango_accessible_factory_class_init (PangoAccessibleFactoryClass *klass)
{
	AtkObjectFactoryClass *class = ATK_OBJECT_FACTORY_CLASS (klass);

	g_return_if_fail(class != NULL);
	class->create_accessible = pango_accessible_factory_create_accessible;
	class->get_accessible_type =
				pango_accessible_factory_get_accessible_type;
}

AtkObjectFactory*
pango_accessible_factory_new (void)
{
	GObject *factory;

	factory = g_object_new (PANGO_TYPE_ACCESSIBLE_FACTORY, NULL);
	g_return_val_if_fail(factory != NULL, NULL);
	return ATK_OBJECT_FACTORY (factory);
} 

static AtkObject* 
pango_accessible_factory_create_accessible (GObject     *obj)
{
	PangoLayout* widget;

	widget = (PangoLayout *) obj;
	return pango_accessible_new (widget);
}

static GType
pango_accessible_factory_get_accessible_type (void)
{
    return PANGO_TYPE_ACCESSIBLE;
}
