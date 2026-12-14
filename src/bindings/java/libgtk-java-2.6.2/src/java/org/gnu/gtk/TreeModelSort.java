/*
 * Java-Gnome Bindings Library
 *
 * Copyright 1998-2004 the Java-Gnome Team, all rights reserved.
 *
 * The Java-Gnome bindings library is free software distributed under
 * the terms of the GNU Library General Public License version 2.
 */

package org.gnu.gtk;

import java.util.HashMap;
import org.gnu.glib.GObject;
import org.gnu.glib.Handle;
import org.gnu.glib.Type;

/**
 * Class for sorting the rows of a base {@link TreeModel}.  The underlying
 * TreeModel us sorted using a comparison function.  The comparison function
 * is set with the <tt>{@link #setSortMethod}</tt> method.
 */
public class TreeModelSort extends TreeModel implements TreeSortable {

    // Hash to store the TreeIterComparison objects used to sort a column.
    protected HashMap sortMethods = null;

    /** For internal use only. */
    protected TreeModelSort( Handle handle ) {
        super( handle );
    }

    /**
     * Create a new TreeModelSort using the given TreeModel as the underlying
     * data model.
     */
    public TreeModelSort(TreeModel model) {
        super(gtk_tree_model_sort_new_with_model( model.getHandle() ));
    }

    /**
     * Retrieve the runtime type used by the GLib library.
     */
    public static Type getType() {
        return new Type(gtk_tree_model_sort_get_type());
    }

    /**
     * Return the underlying data model.
     */
    public TreeModel getModel() {
        return (TreeModel)getGObjectFromHandle(gtk_tree_model_sort_get_model(getHandle()));
    }

    /**
     * Set the column in the list to sort on.
     */
    public void setSortColumn( DataColumn column, SortType order ) {
        TreeSortableHelper.setSortColumn( this, column, order );
    }

    /**
     * Get a DataColumn object representing the currently sorted column.  This
     * is not the same DataColumn used to create the store.  It is only of type
     * DataColumn (not DataColumnString, etc).  It can be compared with another
     * DataColumn object using the <tt>{@link DataColumn#equals}</tt> method.
     *
     * @return A DataColumn object representing the currently sorted column or
     * <tt>null</tt> if there is no column currently sorted.
     */
    public DataColumn getSortColumn() {
        return TreeSortableHelper.getSortColumn( this );
    }

    /**
     * Get the current sorting order of the store.
     *
     * @return A SortType object defining the current sorting order of the 
     * store or <tt>null</tt> if there is no current sort order.
     */
    public SortType getSortOrder() {
        return TreeSortableHelper.getSortOrder( this );
    }

    /**
     * Set the class used to sort the list according to the values stored
     * in the given DataColumn.
     */
    public void setSortMethod( TreeIterComparison method, DataColumn column ) {
        TreeSortableHelper.setSortMethod( this, method, column );
    }

    /**
     * Call-back method invoked by the JNI code when sorting is required.  This
     * is for internal use only.
     */
    public int handleCompareFunc( Handle model, Handle aIter, 
                                  Handle bIter, int col ) {
        TreeIterComparison method = TreeSortableHelper.getMethod( this, col );
        if ( method != null ) {
            TreeModel mdl = (TreeModel)getGObjectFromHandle( model );
            TreeIter a = new TreeIter( aIter, mdl );
            TreeIter b = new TreeIter( bIter, mdl );
            return method.compareTreeIters( mdl, a, b );
        } else {
            return 0;
        }
    }

    native static final protected int gtk_tree_model_sort_get_type();
    native static final protected Handle gtk_tree_model_sort_new_with_model(Handle childModel);
    native static final protected Handle gtk_tree_model_sort_get_model(Handle treeModel);

    // Implemented in C, but not in Java.
    native static final protected Handle gtk_tree_model_sort_convert_child_path_to_path(Handle treeModel, Handle childPath);
    native static final protected void gtk_tree_model_sort_convert_child_iter_to_iter(Handle treeModel, Handle childIter, Handle sortIter);
    native static final protected Handle gtk_tree_model_sort_convert_path_to_child_path(Handle treeModel, Handle sortedPath);
    native static final protected void gtk_tree_model_sort_convert_iter_to_child_iter(Handle treeModel, Handle childIter, Handle sortedIter);
    native static final protected void gtk_tree_model_sort_clear_cache(Handle treeModel);

    // Not implemented.
    //native static final protected void gtk_tree_model_sort_reset_default_sort_func(Handle treeModel);
    //native static final protected boolean gtk_tree_model_sort_iter_is_valid(Handle treeModel, Handle iter);
}
