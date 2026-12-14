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
public class EventSelection extends Boxed 
{
    /****************************************
     * BEGINNING OF GENERATED CODE
     ****************************************/
    native static final protected int getType (Handle obj);
    native static final protected Handle getWindow (Handle obj);
    native static final protected boolean getSendEvent (Handle obj);
    native static final protected int getSelection (Handle obj);
    native static final protected int getTarget (Handle obj);
    native static final protected int getProperty (Handle obj);
    native static final protected Handle getRequestor (Handle obj);
    native static final protected int getTime (Handle obj);
    /****************************************
     * END OF GENERATED CODE
     ****************************************/
}

