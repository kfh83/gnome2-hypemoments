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
public class EventDND extends Boxed 
{
    /****************************************
     * BEGINNING OF JNI CODE
     ****************************************/
    native static final protected int getType (Handle obj);
    native static final protected Handle getWindow (Handle obj);
    native static final protected boolean getSendEvent (Handle obj);
    native static final protected Handle getContext (Handle obj);
    native static final protected int getTime (Handle obj);
    native static final protected short getXRoot (Handle obj);
    native static final protected short getYRoot (Handle obj);
    /****************************************
     * END OF JNI CODE
     ****************************************/
}

