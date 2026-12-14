/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gdk;
import org.gnu.glib.Enum;
public class Colorspace extends Enum 
{
    static final private int _RGB = 0;
    static final public org.gnu.gdk.Colorspace RGB = new org.gnu.gdk.Colorspace (_RGB);
    static final private org.gnu.gdk.Colorspace[] theInterned = new org.gnu.gdk.Colorspace[] 
    {
        RGB 
    }

;
    static private java.util.Hashtable theInternedExtras;
    static final private org.gnu.gdk.Colorspace theSacrificialOne = new org.gnu.gdk.Colorspace (0);
    static public org.gnu.gdk.Colorspace intern (int value) 
    {
        if (value < theInterned.length) 
        {
            return theInterned[value];
        }
        theSacrificialOne.value_ = value;
        if (theInternedExtras == null) 
        {
            theInternedExtras = new java.util.Hashtable();
        }
        org.gnu.gdk.Colorspace already = (org.gnu.gdk.Colorspace) theInternedExtras.get (
            theSacrificialOne);
        if (already == null) 
        {
            already = new org.gnu.gdk.Colorspace(value);
            theInternedExtras.put(already, already);
        }
        return already;
    }

    private Colorspace (int value) 
    {
        value_ = value;
    }

    public org.gnu.gdk.Colorspace or (org.gnu.gdk.Colorspace other) 
    {
        return intern(value_ | other.value_);
    }

    public org.gnu.gdk.Colorspace and (org.gnu.gdk.Colorspace other) 
    {
        return intern(value_ & other.value_);
    }

    public org.gnu.gdk.Colorspace xor (org.gnu.gdk.Colorspace other) 
    {
        return intern(value_ ^ other.value_);
    }

    public boolean test (org.gnu.gdk.Colorspace other) 
    {
        return (value_ & other.value_) == other.value_;
    }


}

