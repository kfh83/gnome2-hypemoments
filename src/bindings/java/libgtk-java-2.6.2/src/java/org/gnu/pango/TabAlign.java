/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.pango;
import org.gnu.glib.Enum;

/**
 * A PangoTabAlign specifies where a tab stop appears relative to the text
 */
public class TabAlign extends Enum 
{
    /****************************************
     * BEGINNING OF GENERATED CODE
     ****************************************/
    static final private int _LEFT = 0;
	/** the tab stop appears to the left of the text. */
    static final public org.gnu.pango.TabAlign LEFT = new org.gnu.pango.TabAlign (_LEFT);
    static final private org.gnu.pango.TabAlign[] theInterned = new org.gnu.pango.TabAlign[] 
    {
        LEFT 
    }

;
    static private java.util.Hashtable theInternedExtras;
    static final private org.gnu.pango.TabAlign theSacrificialOne = new org.gnu.pango.TabAlign (0);
    static public org.gnu.pango.TabAlign intern (int value) 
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
        org.gnu.pango.TabAlign already = (org.gnu.pango.TabAlign) theInternedExtras.get (
            theSacrificialOne);
        if (already == null) 
        {
            already = new org.gnu.pango.TabAlign(value);
            theInternedExtras.put(already, already);
        }
        return already;
    }

    private TabAlign (int value) 
    {
        value_ = value;
    }

    public org.gnu.pango.TabAlign or (org.gnu.pango.TabAlign other) 
    {
        return intern(value_ | other.value_);
    }

    public org.gnu.pango.TabAlign and (org.gnu.pango.TabAlign other) 
    {
        return intern(value_ & other.value_);
    }

    public org.gnu.pango.TabAlign xor (org.gnu.pango.TabAlign other) 
    {
        return intern(value_ ^ other.value_);
    }

    public boolean test (org.gnu.pango.TabAlign other) 
    {
        return (value_ & other.value_) == other.value_;
    }

    /****************************************
     * END OF GENERATED CODE
     ****************************************/
}

