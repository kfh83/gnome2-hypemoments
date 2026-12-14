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

public class Border extends Boxed 
{

    native static final protected int getLeft (Handle cptr);
    native static final protected int getRight (Handle cptr);
    native static final protected int getTop (Handle cptr);
    native static final protected int getBottom (Handle cptr);

}

