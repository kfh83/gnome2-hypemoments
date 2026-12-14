/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.pango;

import org.gnu.glib.Handle;

/**
 * The PangoAttrFloat structure is used to represent attributes with a float or
 * double value.
 */
public class AttrFloat extends Attribute 
{
	/**
	 * Returns the value
	 */ 
	public double getValue(){
		return getValue(handle);
	}
    /****************************************
     * BEGINNING OF GENERATED CODE
     ****************************************/
    native static final protected double getValue (Handle obj);
    /****************************************
     * END OF GENERATED CODE
     ****************************************/
}

