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
 * See {@link TextView} description for an overview of the related objects. 
 */
public class TextTagTable extends GObject 
{
	 protected TextTagTable(Handle handle){
		 super(handle);
	 }

	 /**
	  * Constructs a new table, containing no tags
	  */
	 public TextTagTable(){
		 super(gtk_text_tag_table_new ());
	}

	/**
	 * Add a tag to the table. The tag is assigned the highest priority in the
	 * table.
	 *
	 * <p>tag must not be in a tag table already, and may not have the same name
	 * as an already-added tag.
	 */
	 public void add(TextTag tag){
		 gtk_text_tag_table_add(getHandle(), tag.getHandle());
	 }

	 /**
	  * Remove a tag from the table. 
	  */
	 public void remove(TextTag tag){
		 gtk_text_tag_table_remove(getHandle(), tag.getHandle());
	 }

	 /**
	  * Look up a named tag.
	  * @param name name of a tag
	  * @return The tag, or <code>null</code> if no tag exists by that name.
	  */
	 public TextTag lookup(String name){
	     Handle tagHandle = gtk_text_tag_table_lookup(getHandle(), name);
	     if (null == tagHandle)
	     	return null;
	     GObject obj = getGObjectFromHandle(tagHandle);
	     if (null != obj)
	     	return (TextTag)obj;
	     return new TextTag(tagHandle);
	 }
	
	 /**
	  * Returns the size of the table (number of tags)
	  */
	 public int getSize(){
		 return gtk_text_tag_table_get_size(getHandle());
	 }

	 /* 
	  * TODO:
	  * - foreach function
	  * - signals: tag-added   tag-changed   tag-removed
	  */
	/**
	 * Retrieve the runtime type used by the GLib library.
	 */
	public static Type getType() {
		return new Type(gtk_text_tag_table_get_type());
	}

    native static final protected int gtk_text_tag_table_get_type ();
    native static final protected Handle gtk_text_tag_table_new ();
    native static final protected void gtk_text_tag_table_add (Handle table, Handle tag);
    native static final protected void gtk_text_tag_table_remove (Handle table, Handle tag);
    native static final protected Handle gtk_text_tag_table_lookup (Handle table, String name);
    native static final protected int gtk_text_tag_table_get_size (Handle table);
}

