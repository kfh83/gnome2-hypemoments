/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gtk.event;

/**
 * Listener for the {@link org.gnu.gtk.CellEditable} class.
 */
public interface CellEditableListener {
	/**
	 * This method is called whenever a CellEditable event occurs.
	 */
	public void cellEditableEvent(CellEditableEvent event );

}
