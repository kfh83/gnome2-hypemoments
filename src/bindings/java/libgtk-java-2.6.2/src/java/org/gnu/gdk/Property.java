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

public class Property extends Boxed 
{
    /****************************************
     * BEGINNING OF JNI CODE
     ****************************************/
    native static final protected boolean gdk_property_get (Handle window, int property, int type, 
        long offset, long length, int pdelete, int [] actualPropertyType, int [] actualFormat, int []
        actualLength, byte[] data);
    native static final protected void gdk_property_change (Handle window, int property, int type, int 
        format, int mode, byte[] data, int numElements);
    native static final protected void gdk_property_delete (Handle window, int property);
    /****************************************
     * END OF JNI CODE
     ****************************************/
}

