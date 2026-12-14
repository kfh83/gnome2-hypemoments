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
 * Listener for the {@link org.gnu.gtk.StatusBar} widget.
 */
public interface StatusBarListener {
	/**
	 * This method is called whenever a StatusBar event occurs.
	 */
	public void statusBarEvent(StatusBarEvent event );

}
