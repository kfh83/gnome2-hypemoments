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
 * This is the listener interface for receiving entry events.
 * 
 * @see EntryEvent
 */
public interface EntryListener {
	/**
	 * Indicates that the <code>Entry</code> has fired an event.
	 * 
	 * @param event The event that identifies the details of the event
	 */	
	public void entryEvent(EntryEvent event);
	
}
