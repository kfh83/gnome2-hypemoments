package org.gnu.glade;

import java.lang.reflect.Method;

import org.gnu.gtk.event.EntryEvent;
import org.gnu.gtk.event.EntryListener;

/**
 * EditableListener delegate class.
 *
 * @author Tom Ball
 */
class EntryDelegate extends ListenerDelegate implements EntryListener {

	public EntryDelegate(String signal, Object owner, Method handler, Object target) throws NoSuchMethodException {
		super(signal, owner, handler, target);
	}

	public void entryEvent(EntryEvent event) {
		fireEvent(event);
	}
}
