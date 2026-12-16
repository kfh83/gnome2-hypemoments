/*
 *  arch-tag: Implementation of RBTreeView (thin GtkTreeView subclass)
 *
 *  Copyright (C) 2002 Jorn Baayen <jorn@nl.linux.org>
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
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 */

#include "rb-tree-view.h"
#include "rb-tree-view-column.h"

GType
rb_tree_view_get_type (void)
{
	static gsize rb_tree_view_type = 0;

	if (g_once_init_enter (&rb_tree_view_type)) {
		static const GTypeInfo our_info =
		{
			sizeof (RBTreeViewClass),
			NULL,
			NULL,
			NULL,
			NULL,
			NULL,
			sizeof (RBTreeView),
			0,
			NULL,
			NULL
		};

		GType type = g_type_register_static (GTK_TYPE_TREE_VIEW,
						     "RBTreeView",
						     &our_info, 0);
		g_once_init_leave (&rb_tree_view_type, type);
	}

	return (GType) rb_tree_view_type;
}

RBTreeView *
rb_tree_view_new (void)
{
	return RB_TREE_VIEW (g_object_new (RB_TYPE_TREE_VIEW,
					   "enable-search", FALSE,
					   NULL));
}

RBTreeView *
rb_tree_view_new_with_model (GtkTreeModel *model)
{
	return RB_TREE_VIEW (g_object_new (RB_TYPE_TREE_VIEW,
					   "model", model,
					   NULL));
}
