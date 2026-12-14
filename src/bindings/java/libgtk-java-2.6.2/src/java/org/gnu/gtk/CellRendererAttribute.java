/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gtk;

/**
 * {@link CellRenderer}s have attributes which can be set based on data from the
 * {@link TreeModel} (currently only implemented by {@link ListStore} and {@link
 * TreeStore}). Mapping renderer attributes to TreeModel dataBlocks is done via
 * the {@link TreeViewColumn} object. 
 *
 * <p>For a full overview of the tree and list objects, please see the {@link
 * TreeView} widget description.
 */
public class CellRendererAttribute{
	private String attrib;

	public String toString(){
		return attrib;
	}

	protected CellRendererAttribute(String attr){
		attrib = attr;
	}
}
