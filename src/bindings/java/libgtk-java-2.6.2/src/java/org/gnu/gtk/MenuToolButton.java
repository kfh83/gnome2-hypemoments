/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gtk;

import org.gnu.glib.GObject;
import org.gnu.glib.Handle;
import org.gnu.glib.Type;

/**
 * A {@link ToolItem} containing a button with an additional dropdown menu.
 * <p>
 * A MenuToolButton is a {@link ToolItem} that contains a button and a
 * small additional button with an arrow. When clicked, the arrow
 * button pops up a dropdown menu.
 *
 * @since 2.6
 */
public class MenuToolButton extends ToolButton {

    /**
     * Construct a MenuToolButton from a native handle.  For internal use
     * only!
     */
    public MenuToolButton( Handle handle ) {
        super( handle );
    }

    /**
     * Create a new MenuToolButton.  No icon widget or label will be set.
     */
    public MenuToolButton() {
        super( gtk_menu_tool_button_new( null, null ) );
    }

    /**
     * Create a new MenuToolButton with the given label.  No icon widget will
     * be set.
     *
     * @param label A String that will be used as label.
     */
    public MenuToolButton( String label ) {
        super( gtk_menu_tool_button_new( (Handle)null, label ) );
    }

    /**
     * Create a new MenuToolButton with the given icon widget.  No label will
     * be set.
     *
     * @param icon A Widget that will be used as icon widget.
     */
    public MenuToolButton( Widget icon ) {
        super( gtk_menu_tool_button_new( icon.getHandle(), (String)null ) );
    }

    /**
     * Create a new MenuToolButton with the given icon widget and label.
     *
     * @param icon A Widget that will be used as icon widget.
     * @param label A String that will be used as label.
     */
    public MenuToolButton( Widget icon, String label ) {
        super( gtk_menu_tool_button_new( icon.getHandle(), label ) );
    }

    /**
     * Create a new MenuToolButton from stock. The new MenuToolButton will
     * contain an icon and label from the stock item indicated by
     * <tt>stockid</tt>.
     *
     * @param stockid The {@link GtkStockItem} to create.
     */
    public MenuToolButton( GtkStockItem stockid ) {
        super( gtk_menu_tool_button_new_from_stock( stockid.getString() ) );
    }

    /**
     * Sets the {@link Menu} that is popped up when the user clicks on
     * the arrow. If <tt>menu</tt> is <tt>null</tt>, the arrow button becomes
     * insensitive.
     */
    public void setMenu( Menu menu ) {
        if ( menu == null ) {
            gtk_menu_tool_button_set_menu( getHandle(), null );
        } else {
            gtk_menu_tool_button_set_menu( getHandle(), menu.getHandle() );
        }
    }

    /**
     * Gets the {@link Menu} associated with this MenuToolButton.
     */
    public Menu getMenu() {
        Handle menu_h = gtk_menu_tool_button_get_menu( getHandle() );
        if ( menu_h == null ) {
            return null;
        }
        GObject obj = getGObjectFromHandle( menu_h );
        if ( obj == null ) {
            return new Menu( menu_h );
        } else {
            return (Menu)menu_h;
        }
    }

    /**
     * Set the tooltip associated with the arrow menu.
     */
    public void setArrowToolTip( ToolTips tooltips, 
                                 String tip_text, String tip_private ) {
        gtk_menu_tool_button_set_arrow_tooltip( getHandle(), 
                                                tooltips.getHandle(),
                                                tip_text, tip_private );
    }

    /**
     * Retrieve the runtime type used by the GLib library.
     */
    public static Type getType() {
        return new Type( gtk_menu_tool_button_get_type() );
    }

    native static final private int gtk_menu_tool_button_get_type();
    native static final private Handle gtk_menu_tool_button_new(Handle icon_widget, String label);
    native static final private Handle gtk_menu_tool_button_new_from_stock(String stock_id);
    native static final private void gtk_menu_tool_button_set_menu(Handle button, Handle menu);
    native static final private Handle gtk_menu_tool_button_get_menu(Handle button);
    native static final private void gtk_menu_tool_button_set_arrow_tooltip(Handle button, Handle tooltips, String tip_text, String tip_private);

}

