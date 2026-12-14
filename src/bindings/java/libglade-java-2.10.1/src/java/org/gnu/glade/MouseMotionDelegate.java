/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */
package org.gnu.glade;

import java.lang.reflect.Method;

import org.gnu.gtk.event.MouseEvent;
import org.gnu.gtk.event.MouseMotionEvent;
import org.gnu.gtk.event.MouseMotionListener;

/**
 * MouseMotionListener delegate class.
 */
public class MouseMotionDelegate extends ListenerDelegate implements
		MouseMotionListener {

	public MouseMotionDelegate(String signal, Object owner, Method handler, Object target) throws NoSuchMethodException {
		super(signal, owner, handler, target);
	}

	public boolean mouseMotionEvent( MouseMotionEvent event ) {
		return fireEvent(event);
	}

}
