/*
 * Java-Gnome Bindings Library
 * 
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 * 
 * The Java-Gnome bindings library is free software distributed under the terms
 * of the GNU Library General Public License version 2.
 */

package org.gnu.gtk.event;

/**
 * This is the listener interface for receiving ToolBar events.
 * 
 * @see ToolBarEvent
 */
public interface ToolBarListener {

	/**
	 * Indicates that the <code>ToolBar</code> has fired an event.
	 * 
	 * @param event The event that identifies the details of the event.
	 */
	public boolean toolBarEvent(ToolBarEvent event);
}
