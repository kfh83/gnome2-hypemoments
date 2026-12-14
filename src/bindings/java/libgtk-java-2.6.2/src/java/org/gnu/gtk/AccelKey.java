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
public class AccelKey extends Boxed 
{
	protected AccelKey() {}
	
	
    native static final protected int getAccelKey (Handle cptr);
    native final protected void setAccelKey (Handle cptr, int accel_key);
    native static final protected int getAccelMods (Handle cptr);
    native final protected void setAccelMods (Handle cptr, int accel_mods);
    native static final protected int getAccelFlags (Handle cptr);
    native final protected void setAccelFlags (Handle cptr, int accel_flags);
}

