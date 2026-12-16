/*
 *  Copyright (C) 2004 Christian Persch
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 *  $Id: ephy-link-action.c,v 1.1 2004/12/24 00:21:15 chpe Exp $
 */

#include "config.h"

#include "ephy-link-action.h"
#include "ephy-link.h"

GType
ephy_link_action_get_type (void)
{
	static gsize type = 0;

	if (g_once_init_enter (&type))
	{
		static const GTypeInfo our_info =
		{
			sizeof (EphyLinkActionClass),
			NULL, /* base_init */
			NULL, /* base_finalize */
			NULL, /* class_init */
			NULL,
			NULL, /* class_data */
			sizeof (EphyLinkAction),
			0,   /* n_preallocs */
			NULL, /* instance_init */
			NULL  /* value_table */
		};
		static const GInterfaceInfo link_info = 
		{
			NULL,
			NULL,
			NULL
		};
		GType g_type;

		g_type = g_type_register_static (GTK_TYPE_ACTION,
						 "EphyLinkAction",
						 &our_info, G_TYPE_FLAG_ABSTRACT);
		g_type_add_interface_static (g_type,
					     EPHY_TYPE_LINK,
					     &link_info);
		g_once_init_leave (&type, g_type);
	}

	return type;
}
