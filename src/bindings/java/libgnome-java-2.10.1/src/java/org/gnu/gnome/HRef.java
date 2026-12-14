/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gnome;
import org.gnu.glib.Handle;
import org.gnu.glib.Type;
import org.gnu.gtk.Button;
/**
 * The HRef widget displays a frameless button that, when
 * selected, issues a command for the web browser to connect to a web
 * site. The actual command to the browser is defined globally as the
 * default member of URL Handler list in the GNOME Control Center.
 */
public class HRef extends Button {

	/**
	 * Creates a new HRef with the given URL and label.
	 * @param url The URL to show in the web browser when the HRef is clicked.
	 * @param lable The caption for the HRef.
	 */
	public HRef(String url, String lable) {
		super(gnome_href_new(url, lable));
	}

	/**
	 * Construct a HRef using a handle to a native resource.
	 */
	public HRef(Handle handle) {
	    super(handle);
	}

	/**
	 * Returns the caption for the HRef.
	 * @return The text displayed by the HRef.
	 */
	public String getText() {
		return new String(gnome_href_get_text(getHandle()));
	}

	/**
	 * Returns the URL referenced by the HRef.
	 * @return The url to show when the HRef is clicked.
	 */
	public String getURL() {
		return new String(gnome_href_get_url(getHandle()));
	}

	/**
	 * Returns the caption for the HRef.
	 * @param text The text displayed by the HRef.
	 */
	public void setText(String text) {
		gnome_href_set_text(getHandle(), text);
	}

	/**
	 * Returns the URL referenced by the HRef.
	 * @param url The url to show when the HRef is clicked.
	 */
	public void setURL(String url) {
		gnome_href_set_url(getHandle(), url);
	}

	/**
	 * Retrieve the runtime type used by the GLib library.
	 */
	public static Type getType() {
		return new Type(gnome_href_get_type());
	}


	native static final protected int gnome_href_get_type();
	native static final protected Handle gnome_href_new(String url, String lable);
	native static final protected void gnome_href_set_url(Handle href, String url);
	native static final protected String gnome_href_get_url(Handle href);
	native static final protected void gnome_href_set_text(Handle href, String text);
	native static final protected String gnome_href_get_text(Handle label);

}
