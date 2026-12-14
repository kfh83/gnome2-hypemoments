/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gdk;
import org.gnu.glib.Boxed;
import org.gnu.glib.Handle;
/**
 *
 */
public class EventNoExpose extends Boxed 
{
	public EventNoExpose(Handle handle) {
		this.handle = handle;
	}

	public Window getWindow() {
		return new Window(getWindow(handle));
	}

	public boolean getSendEvent() {
		return getSendEvent(handle);
	}

    /****************************************
     * BEGINNING OF GENERATED CODE
     ****************************************/
    native static final protected int getType (Handle obj);
    native static final protected Handle getWindow (Handle obj);
    native static final protected boolean getSendEvent (Handle obj);
    /****************************************
     * END OF GENERATED CODE
     ****************************************/
}
