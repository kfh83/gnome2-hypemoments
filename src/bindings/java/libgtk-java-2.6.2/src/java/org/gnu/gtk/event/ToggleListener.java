/*
 * Java-Gnome Bindings Library
 *
 * * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome Team Members:
 *   Jean Van Wyk <jeanvanwyk@iname.com>
 *   Jeffrey S. Morgan <jeffrey.morgan@bristolwest.com>
 *   Dan Bornstein <danfuzz@milk.com>
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gtk.event;

/**
 * A Listener interface for toggle events. 
 */
public interface ToggleListener {
	/**
	 * If the listener is added to the {@link org.gnu.gtk.ToggleButton} widget,
	 * this method is called whenever the widget is toggled.
	 */
	public void toggleEvent(ToggleEvent event );

}
