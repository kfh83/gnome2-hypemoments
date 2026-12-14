/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gtk.event;

import org.gnu.gtk.ToggleAction;


/**
 */
public interface ToggleActionEntryListener {

	/**
	 * This method is called whenever an action event occurs.
	 */
	public void actionEvent(ToggleAction action);
}
