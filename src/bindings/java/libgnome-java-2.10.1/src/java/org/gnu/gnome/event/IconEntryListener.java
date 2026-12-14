/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gnome.event;

/**
 * Listener for the {@link org.gnu.gnome.IconEntry} widget.
 */
public interface IconEntryListener {
	/**
	 * This method is called whenever a IconEntry event occurs.
	 */
	public void iconEntryEvent(IconEntryEvent event);

}
