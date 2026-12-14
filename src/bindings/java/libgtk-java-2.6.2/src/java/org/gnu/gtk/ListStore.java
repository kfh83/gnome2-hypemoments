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
import org.gnu.glib.Handle;
import org.gnu.glib.Type;
import org.gnu.glib.Value;

/**
 * The ListStore is the gtk Model used for constructing Lists and tables to be
 * displayed within {@link TreeView} widgets. For full details of what objects
 * are needed to construct lists and tables, please see the {@link TreeView}
 * description.
 *
 * <p>The list store has a number of {@link DataColumn}s, or data 'columns' associated
 * with it. These do <em>not</em> correspond to the organisation of the output
 * into columns. The data store can in fact be used with any number of treeView
 * widgets, each displaying a different part of the data. In these Java
 * bindings, we will try to use the term dataBlock for the data in the ListStore
 * and Column to refer to the columns to be displayed. The data to be displayed
 * is set in the {@link TreeViewColumn} objects, by associating properties of
 * {@link CellRenderer}'s with the data block used in this object.
 *
 * @author Mark Howard &lt;mh@debian.org&gt;
 */
public class ListStore extends TreeModel implements TreeSortable, TreeDragSource, TreeDragDest
{
	// Hash to store the TreeIterComparison objects used to sort a column.
	protected HashMap sortMethods = null;

	/**
	 * Constructs a new ListStore object for storing data in a list style
	 * manner. The data is stored in a set of numbered data blocks, each one of
	 * which can then be displayed in a column by setting the appropriate
	 * attribute mapping of the CellRenderers.
	 * @param dataColumns a list of dataColumns for the store. These should be
	 * created as private variables of the required type - they will be needed
	 * later.
	 */
	public ListStore(DataColumn[] dataColumns){
		super(init(dataColumns));
	}
	
	private static Handle init(DataColumn[] dataColumns) { 
	    int[] intTypes = new int[ dataColumns.length ];
		for (int i=0; i<intTypes.length; i++){
			intTypes[i] = dataColumns[i].getType().getTypeHandle();
			dataColumns[i].setColumn(i);
		}
		return gtk_list_store_newv(dataColumns.length, intTypes);
	}

	public void setColumnTypes(DataColumn[] dataColumns) {
	    int[] intTypes = new int[ dataColumns.length ];
		for (int i=0; i<intTypes.length; i++){
			intTypes[i] = dataColumns[i].getType().getTypeHandle();
			dataColumns[i].setColumn(i);
		}
		gtk_list_store_set_column_types(getHandle(), dataColumns.length, intTypes);
	}

	/**
	 * Sets a value in the data store. To display the data in the widget, you
	 * need to associate the datablock with the renderer, using methods of the
	 * {@link TreeViewColumn}.
	 * @param iter A valid iterator which specifies the row in which the data
	 * should be set.  Iterators can be gained by using methods such as 
	 * {@link #appendRow()}.
	 * @param dataBlock The data block to store the value in.
	 * @param value The value to store. This <em>must</em> be of the same type
	 * for the column as that set in the constructor to the ListStore.
	 */
	public void setValue( TreeIter iter, DataColumnString dataBlock, String value){
		Value val = new Value( Type.STRING() );
		val.setString( value );
		gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle() );
	}

	/**
	 * Sets a value in the dataStore. The type of the value <em>must</em> match
	 * the type set for that dataBlock in the constructor.  <p>This does not
	 * make the data visible in any of the widgets which use the class - to do
	 * that, you have to construct a {@link TreeViewColumn} and add it to the
	 * {@link TreeView}; construct and add a {@link CellRenderer} to that; and
	 * finally associate the properties of the CellRenderer with the dataBlocks,
	 * using the {@link TreeViewColumn#addAttributeMapping(CellRenderer, CellRendererAttribute,
	 * DataColumn)} method.  @param dataBlock The datablock in which the data should be
	 * stored.
	 * @param dataBlock The data block in which to store the data
	 * @param iter Valid iterator for the data row in which the value is to be
	 * set. These can be gotten using methods such as {@link #appendRow()}.
	 * @param value The value to be set. 
	 */
	public void setValue(TreeIter iter, DataColumnStockItem dataBlock, GtkStockItem value) {
		Value val = new Value(Type.STRING());
		val.setString( value.getString() );
		gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle());
	}
	
	/**
	 * Sets a value in the dataStore. The type of the value <em>must</em> match
	 * the type set for that dataBlock in the constructor.  <p>This does not
	 * make the data visible in any of the widgets which use the class - to do
	 * that, you have to construct a {@link TreeViewColumn} and add it to the
	 * {@link TreeView}; construct and add a {@link CellRenderer} to that; and
	 * finally associate the properties of the CellRenderer with the dataBlocks,
	 * using the {@link TreeViewColumn#addAttributeMapping(CellRenderer, CellRendererAttribute,
	 * DataColumn)} method.  @param dataBlock The datablock in which the data should be
	 * stored.
	 * @param dataBlock The data block in which to store the data
	 * @param iter Valid iterator for the data row in which the value is to be
	 * set. These can be gotten using methods such as {@link #appendRow()}.
	 * @param value The value to be set.
	 */
	public void setValue(TreeIter iter, DataColumnIconSize dataBlock, IconSize value) {
		Value val = new Value(Type.INT());
		val.setInteger(value.getValue());
		gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle());
	}

	
	/**
	 * Sets a value in the data store. To display the data in the widget, you
	 * need to associate the datablock with the renderer, using methods of the
	 * {@link TreeViewColumn}.
	 * @param iter A valid iterator which specifies the row in which the data
	 * should be set.  Iterators can be gained by using methods such as 
	 * {@link #appendRow()}.
	 * @param dataBlock The data block to store the value in. 
	 * @param value The value to store. This <em>must</em> be of the same type
	 * for the column as that set in the constructor to the ListStore.
	 */
	public void setValue( TreeIter iter, DataColumnInt dataBlock, int value){
		Value val = new Value( Type.INT() );
		val.setInteger( value );
		gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle() );
	}
	
	/**
	 * Sets a value in the data store. To display the data in the widget, you
	 * need to associate the datablock with the renderer, using methods of the
	 * {@link TreeViewColumn}.
	 * @param iter A valid iterator which specifies the row in which the data
	 * should be set.  Iterators can be gained by using methods such as 
	 * {@link #appendRow()}.
	 * @param dataBlock The data block to store the value in.
	 * @param value The value to store. This <em>must</em> be of the same type
	 * for the column as that set in the constructor to the ListStore.
	 */
	public void setValue( TreeIter iter, DataColumnBoolean dataBlock, boolean value){
		Value val = new Value( Type.BOOLEAN() );
		val.setBoolean( value );
		gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle() );
	}
	
	/**
	 * Sets a value in the data store. To display the data in the widget, you
	 * need to associate the datablock with the renderer, using methods of the
	 * {@link TreeViewColumn}.
	 * @param iter A valid iterator which specifies the row in which the data
	 * should be set.  Iterators can be gained by using methods such as 
	 * {@link #appendRow()}.
	 * @param dataBlock The data block to store the value in. 
	 * @param value The value to store. 
	 */
	public void setValue( TreeIter iter, DataColumnDouble dataBlock, double value){
		Value val = new Value( Type.DOUBLE() );
		val.setDouble( value );
		gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle() );
	}

		/**
	 * Sets a value in the dataStore. The type of the value <em>must</em> match
	 * the type set for that dataBlock in the constructor.  
	 * @param dataBlock The datablock in which the data should be
	 * stored.
	 * @param iter Valid iterator for the data row in which the value is to be
	 * set. These can be gotten using methods such as {@link #appendRow()}.
	 * @param value The value to be set.
	 */
	public void setValue(TreeIter iter, DataColumnObject dataBlock, Object value) {
		Value val = new Value(Type.JAVA_OBJECT());
		val.setJavaObject(value);
		gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle());
	}

	/**
	 * Sets a value in the dataStore. The type of the value <em>must</em> match
	 * the type set for that dataBlock in the constructor.  <p>This does not
	 * make the data visible in any of the widgets which use the class 
	 * @param dataBlock The datablock in which the data should be
	 * stored.
	 * @param iter Valid iterator for the data row in which the value is to be
	 * set. These can be gotten using methods such as {@link #appendRow()}.
	 * @param value The value to be set. This <em>must</em> match the type for
	 * that dataBlock, as set in the constructor.
	 */
	public void setValue(TreeIter iter, DataColumnPixbuf dataBlock, org.gnu.gdk.Pixbuf value) {
          Value val = new Value(Type.PIXBUF());
          val.setPixbuf(value);
          gtk_list_store_set_value(getHandle(), iter.getHandle(), dataBlock.getColumn(), val.getHandle());
 	}


	/**
	 * Removes the given row from the list store. After being removed, 
	 * <code>iter</code> is set to be the next valid row, or invalidated if it 
	 * pointed to the last row in this store.
	 * @param iter iterator for the row to be removed.
	 * @return TRUE if iter is valid, FALSE if not.
	 */
	public boolean removeRow(TreeIter iter){
		return gtk_list_store_remove(getHandle(), iter.getHandle());
	}

	/**
	 * Creates a new row at <code>position</code>. If position is larger than the 
	 * number of rows on the list, then the new row will be appended to the list. 
	 * @param position The position to place the new row, starting at 0.
	 * @return Iterator for the new row
	 */
	public TreeIter insertRow(int position){
		return new TreeIter( gtk_list_store_insert(getHandle(), position), (TreeModel) this );
	}
	
	/**
	 * Inserts a new row before sibling. If sibling is NULL, then the row will
	 * be appended to the end of the list. iter will be changed to point to this
	 * new row.
	 * @param sibling 
	 * @return Iterator for the new row
	 */
	public TreeIter insertRowBefore(TreeIter sibling){
		return new TreeIter( gtk_list_store_insert_before(getHandle(), sibling.getHandle()), (TreeModel) this  );
	}

	/**
	 * Inserts a new row after sibling. If sibling is NULL, then the row will be 
	 * prepended to the beginning of the list. iter will be changed to point 
	 * to this new row.
	 * @param sibling
	 * @return Iterator for the new row.
	 */
	public TreeIter insertRowAfter(TreeIter sibling){
		return new TreeIter( gtk_list_store_insert_after(getHandle(), sibling.getHandle()), (TreeModel) this  );
	}

	/**
	 * Prepends a new row to list_store. The <tt>iter</tt> will be
	 * changed to point to this new row. The row will be empty
	 * after this function is called.
	 * @return Iterator for the new row
	 */
	public TreeIter prependRow(){
		return new TreeIter( gtk_list_store_prepend(getHandle()), (TreeModel) this  );
	}

	/**
	 * Appends a new row to the store
	 * @return Iterator for the new row
	 */
	public TreeIter appendRow(){
		return new TreeIter( gtk_list_store_append(getHandle()), (TreeModel) this  );
	}

	/**
	 * Removes all rows from the list store.
	 */
	public void clear(){
		gtk_list_store_clear(getHandle());
	}

	/**
	 * Retrieve the runtime type used by the GLib library.
	 */
	public static Type getType() {
		return new Type(gtk_list_store_get_type());
	}

	// 
	// TreeSortable interface.
	//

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

	public void setDragDestListener( TreeDragDestListener listener ){
		// TODO
		throw new RuntimeException("Not yet implemented");
	}

	public void setDragSourceListener( TreeDragSourceListener listener ){
		// TODO
		throw new RuntimeException("Not yet implemented");
	}

	/**
	 * Swaps a and b in the same level of tree_store. Note that this function
	 * only works with unsorted stores.
	 *
	 * @since 2.2
	 */
	public void swapRows( TreeIter a, TreeIter b ){
		gtk_list_store_swap(getHandle(), a.getHandle(), b.getHandle());
	}

	/**
	 * Moves iter to the end of the model
	 *
	 * @since 2.2
	 */
	public void moveRowToEnd(TreeIter iter ){
		gtk_list_store_move_before(getHandle(), iter.getHandle(), null);
	}

	/**
	 * Moves iter in this store to the position after
	 * position. The <tt>iter</tt> and <tt>position</tt> should be in the
	 * same level. Note that this function only works with
	 * unsorted stores.
	 *
	 * @since 2.2
	 */
	public void moveRowAfter(TreeIter iter, TreeIter position ){
		gtk_list_store_move_after(getHandle(), iter.getHandle(), position.getHandle());
	}

	/**
	 * Moves iter in this store to the start of the store.
	 *
	 * @since 2.2
	 */
	public void moveRowToStart(TreeIter iter ){
		gtk_list_store_move_after(getHandle(), iter.getHandle(), null);
	}

	/**
	 * Moves iter in store to the position before position. The
	 * <tt>iter</tt> and <tt>position</tt> should be in the same
	 * level. Note that this function only works with unsorted
	 * stores.
	 *
	 * @since 2.2
	 */
	public void moveRowBefore(TreeIter iter, TreeIter position ){
		gtk_list_store_move_before(getHandle(), iter.getHandle(), position.getHandle());
	}

	public boolean isIterValid(TreeIter iter) {
		return gtk_list_store_iter_is_valid(getHandle(), iter.getHandle());
	}
	
	public void reorder(int[] newOrder) {
		gtk_list_store_reorder(getHandle(), newOrder);
	}

    native static final protected int gtk_list_store_get_type ();
    native static final protected Handle gtk_list_store_newv (int numColumns, int [] types);
    native static final protected void gtk_list_store_set_column_types (Handle listStore, int numColumns, int [] types);
    native static final protected void gtk_list_store_set_value (Handle listStore, Handle iter, int column, Handle value);
    native static final protected boolean gtk_list_store_remove (Handle listStore, Handle iter);
    native static final protected Handle gtk_list_store_insert (Handle listStore, int position);
    native static final protected Handle gtk_list_store_insert_before (Handle listStore, Handle sibling);
    native static final protected Handle gtk_list_store_insert_after (Handle listStore, Handle sibling);
    native static final protected Handle gtk_list_store_prepend (Handle listStore);
    native static final protected Handle gtk_list_store_append (Handle listStore);
    native static final protected void gtk_list_store_clear (Handle listStore);
    native static final protected boolean gtk_list_store_iter_is_valid(Handle listStore, Handle iter);
    native static final protected void gtk_list_store_reorder(Handle listStore, int[] newOrder);
    native static final protected void gtk_list_store_swap(Handle listStore, Handle iterA, Handle iterB);
    native static final protected void gtk_list_store_move_after(Handle listStore, Handle iter, Handle position);
    native static final protected void gtk_list_store_move_before(Handle listStore, Handle iter, Handle position);
	native protected void tree_sortable_set_sort_column_id( Handle sortable, int col, int order );

//    native static final protected int getRoot (int cptr);
//    native final protected void setRoot (int cptr, int root);
//    native static final protected int getTail (int cptr);
//    native final protected void setTail (int cptr, int tail);
//    native static final protected int getNColumns (int cptr);
//    native final protected void setNColumns (int cptr, int n_columns);
//    native static final protected int getColumnHeaders (int cptr);
//    native final protected void setColumnHeaders (int cptr, int column_headers);
//    native static final protected int getLength (int cptr);
//    native final protected void setLength (int cptr, int length);
//    native static final protected boolean getColumnsDirty (int cptr);
//    native final protected void setColumnsDirty (int cptr, boolean columns_dirty);
}

