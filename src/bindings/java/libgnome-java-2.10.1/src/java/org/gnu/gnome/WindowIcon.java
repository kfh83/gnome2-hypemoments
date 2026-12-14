/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gnome;

import org.gnu.glib.Boxed;
import org.gnu.glib.Handle;
import org.gnu.gtk.Window;

/**
 * @deprecated
 */
public class WindowIcon extends Boxed 
{
	// no instantiations
	private WindowIcon(){}
	
 	/**
 	 * Set an icon for a window.
 	 * @param window The window to set the icon.
 	 * @param filename The filename of the icon
 	 */
 	public static void setIcon(Window window, String filename) {
 		gnome_window_icon_set_from_file(window.getHandle(), filename);
 	}

	/**
	 * Sets the default icon to be used in all windows of the application
	 * @param filename The filename of the icon.
	 */
	public static void setDefaultIcon(String filename){
		gnome_window_icon_set_default_from_file( filename );
	}
 		

    native static final protected void gnome_window_icon_set_from_default (Handle window);
    native static final protected void gnome_window_icon_set_from_file (Handle window, String filename);
    native static final protected void gnome_window_icon_set_from_file_list (Handle window, 
        String[] filenames);
    native static final protected void gnome_window_icon_set_default_from_file (String filename);
    native static final protected void gnome_window_icon_set_default_from_file_list (
        String[] filenames);
    native static final protected void gnome_window_icon_init ();

}

