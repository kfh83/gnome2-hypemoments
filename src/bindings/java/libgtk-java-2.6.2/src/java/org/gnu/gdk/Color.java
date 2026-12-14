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
import org.gnu.glib.GObject;
import org.gnu.glib.Handle;

/**
 * Describes an allocated or unallocated color.
 */
public class Color extends Boxed {

    private boolean handleAllocated = false; // true if created by this class.

	public static final Color RED = new Color(65535, 0, 0);
	public static final Color BLUE = new Color(0, 0, 65535);
	public static final Color GREEN = new Color(0, 65535, 0);
	public static final Color BLACK = new Color(0, 0, 0);
	public static final Color YELLOW = new Color(65535, 65535, 0);
	public static final Color WHITE = new Color(65535, 65535, 65535);
	public static final Color ORANGE = new Color(65535, 51400, 0);

	/**
	 * Construct a Color object from a handle to a native resource.
	 */
	public Color(Handle handle) {
	    this.handle = handle;
	}

	/**
	*	Creates an sRGB color with the specified 
	*	red, green, and blue values in the range (0 - 65535).
	*/
	public Color(int red, int green, int blue) {
	    handle = allocHandle();
	    handleAllocated = true;
	    setRed(handle, red);
	    setBlue(handle, blue);
	    setGreen(handle, green);
	}

	/**
	*	Makes a copy of this color.
	*/
	public Object clone() {
		return new Color(Color.gdk_color_copy(handle));
	}

	protected synchronized void finalize() {
	    if (handle != null) {
		if (handleAllocated)
		    // allocated during initialization
		    freeHandle(handle);
		else
		    // allocated by clone()
		    Color.gdk_color_free(handle);
	    }
	    handle = null;
	}

	/**
	*	Determines whether another object is equal to this Color.
	*/
	public boolean equals(Object color) {
		if (color == null) {
			return false;
		}
		return Color.gdk_color_equal(handle, ((Color) color).handle);
	}

	public int hashCode() {
		return Color.gdk_color_hash(handle);
	}

	/**
	 *	Returns the red component in the range 0-65535 in the default sRGB space.
	 */
	public int getRed() {
		return Color.getRed(handle);
	}

	/**
	 * Sets the red component in the range of 0-65535.
	 */
	public void setRed(short value) {
		Color.setRed(handle, value);
	}

	/**
	 *	Returns the green component in the range 0-65535 in the default sRGB space.
	*/
	public int getGreen() {
		return Color.getGreen(handle);
	}

	/**
	 * Sets the green component in the range of 0-65535.
	 */
	public void setGreen(short value) {
		Color.setGreen(handle, value);
	}

   /**
	*	Returns the blue component in the range 0-65535 in the default sRGB space.
	*/
	public int getBlue() {
		return Color.getBlue(handle);
	}

	/**
	 * Sets the blue component in the range of 0-65535.
	 */
	public void setBlue(short value) {
		Color.setBlue(handle, value);
	}

	/**
	 * 
	 * Returns a string representation of this Color.
	 */
	public String toString() {
		return "Red: "
			+ getRed()
			+ "\n"
			+ "Green: "
			+ getGreen()
			+ "\n"
			+ "Blue: "
			+ getBlue()
			+ "\n";
	}

	/**
	 * Parses a textual specification of a color.  The text string
	 * can be in any of the forms accepted by <i>XParseColor</i>;
	 * these include name for a color from <i>rgb.txt</i>, such
	 * as <i>DarkSlateGray</i> or a hex specification such as
	 * 305050.
	 * @param spec
	 */
	public static Color parse(String spec) {
		Handle hndl = GObject.getNullHandle();
		int val = gdk_color_parse(spec, hndl);
		if (val != 0)
			return new Color(hndl);
		return null;
	}


    private static native Handle allocHandle();
    private static native void freeHandle(Handle handle);
	native static final protected int getPixel(Handle obj);
	native static final protected int getRed(Handle obj);
	native static final protected void setRed(Handle obj, int red);
	native static final protected int getGreen(Handle obj);
	native static final protected void setGreen(Handle obj, int green);
	native static final protected int getBlue(Handle obj);
	native static final protected void setBlue(Handle obj, int blue);
	native static final protected int gdk_color_get_type();
	native static final protected Handle gdk_color_copy(Handle color);
	native static final protected void gdk_color_free(Handle color);
	native static final protected int gdk_color_parse(String spec, Handle color);
	native static final protected int gdk_color_hash(Handle colora);
	native static final protected boolean gdk_color_equal(Handle colora, Handle colorb);

}
