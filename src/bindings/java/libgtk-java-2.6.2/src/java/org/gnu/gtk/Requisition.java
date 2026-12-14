/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gtk;
import org.gnu.glib.Boxed;
import org.gnu.glib.Handle;
public class Requisition extends Boxed 
{
	
	/**
	 * Construct a new Requisition.
	 */
	public Requisition(int width, int height) {
		handle = Requisition.gtk_requisition_new();
		Requisition.setWidth(handle, width);
		Requisition.setHeight(handle, height);
	}
	
	public Requisition(Handle handle) {
		super(handle);
	}
	
	public int getWidth() {
		return getWidth(getHandle());
	}
	
	public void setWidth(int width) {
		setWidth(getHandle(), width);
	}
	
	public int getHeight() {
		return getHeight(getHandle());
	}
	
	public void setHeight(int height) {
		setHeight(getHandle(), height);
	}
	
	native static final protected Handle gtk_requisition_new();
    native static final protected int getWidth (Handle cptr);
    native static final protected void setWidth (Handle cptr, int width);
    native static final protected int getHeight (Handle cptr);
    native static final protected void setHeight (Handle cptr, int height);
    native static final protected Handle gtk_requisition_copy (Handle requisition);
    native static final protected void gtk_requisition_free (Handle requisition);

}

