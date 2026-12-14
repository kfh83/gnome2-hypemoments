package org.gnu.glade;

import java.lang.reflect.Method;

import org.gnu.gtk.event.TreeSelectionEvent;
import org.gnu.gtk.event.TreeSelectionListener;

/**
 * TreeSelectionListener delegate class.
 *
 * @author Tom Ball
 */
class TreeSelectionDelegate extends ListenerDelegate implements TreeSelectionListener {

	public TreeSelectionDelegate(String signal, Object owner, Method handler, Object target)
		throws NoSuchMethodException {
		super(signal, owner, handler, target);
	}

	public void selectionChangedEvent(TreeSelectionEvent event) {
		fireEvent(event);
	}
}
