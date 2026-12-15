/*
 * Authors: Yuedong Du <yuedong.du@sun.com>
 *
 * Copyright (C) 2003 Ximian, Inc.
 */

#include <config.h>
#include "gal-a11y-e-tree-factory.h"
#include "gal-a11y-e-tree.h"

#define CS_CLASS(factory) (G_TYPE_INSTANCE_GET_CLASS ((factory), C_TYPE_STREAM, GalA11yETreeFactoryClass))
static AtkObjectFactoryClass *parent_class;
#define PARENT_TYPE (ATK_TYPE_OBJECT_FACTORY)

/* Static functions */

static GType
gal_a11y_e_tree_factory_get_accessible_type (void)
{
        return GAL_A11Y_TYPE_E_TREE;
}

static AtkObject*
gal_a11y_e_tree_factory_create_accessible (GObject *obj)
{
	AtkObject *accessible;

	accessible = gal_a11y_e_tree_new (obj);

	return accessible;
}

static void
gal_a11y_e_tree_factory_class_init (gpointer g_class, gpointer class_data)
{
	AtkObjectFactoryClass *factory_class = ATK_OBJECT_FACTORY_CLASS (g_class);

	parent_class = g_type_class_ref (PARENT_TYPE);

	factory_class->create_accessible   = gal_a11y_e_tree_factory_create_accessible;
	factory_class->get_accessible_type = gal_a11y_e_tree_factory_get_accessible_type;
}

static void
gal_a11y_e_tree_factory_init (GTypeInstance *instance, gpointer g_class)
{
}

/**
 * gal_a11y_e_tree_factory_get_type:
 * @void: 
 * 
 * Registers the &GalA11yETreeFactory class if necessary, and returns the type ID
 * associated to it.
 * 
 * Return value: The type ID of the &GalA11yETreeFactory class.
 **/
GType
gal_a11y_e_tree_factory_get_type (void)
{
	static gsize type_id = 0;

	if (g_once_init_enter (&type_id)) {
		static const GTypeInfo info = {
			sizeof (GalA11yETreeFactoryClass),
			NULL,
			NULL,
			gal_a11y_e_tree_factory_class_init,
			NULL,
			NULL, /* class_data */
			sizeof (GalA11yETreeFactory),
			0,
			gal_a11y_e_tree_factory_init,
			NULL /* value_tree */
		};

		GType type = g_type_register_static (PARENT_TYPE, "GalA11yETreeFactory", &info, 0);
		g_once_init_leave (&type_id, type);
	}

	return type_id;
}
