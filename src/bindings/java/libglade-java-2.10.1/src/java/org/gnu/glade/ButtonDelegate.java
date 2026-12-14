package org.gnu.glade;

import java.lang.reflect.Method;

import org.gnu.gtk.event.ButtonEvent;
import org.gnu.gtk.event.ButtonListener;

/**
 * ButtonListener delegate class.
 *
 * @author Tom Ball
 */
class ButtonDelegate extends ListenerDelegate implements ButtonListener {

	public ButtonDelegate(String signal, Object owner, Method handler, Object target) throws NoSuchMethodException {
		super(signal, owner, handler, target);
	}

	public void buttonEvent(ButtonEvent event) {
		fireEvent(event);
	}
}
