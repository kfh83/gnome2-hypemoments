AUTOMAKE_OPTIONS = subdir-objects

if BUILD_GCJ
lib_LTLIBRARIES = libgtkjava.la libgtkjni.la 
else
lib_LTLIBRARIES = libgtkjni.la
endif

java_gtk_source_files = \
	src/java/org/gnu/atk/AtkObject.java \
	src/java/org/gnu/atk/Hyperlink.java \
	src/java/org/gnu/atk/Layer.java \
	src/java/org/gnu/atk/ObjectFactory.java \
	src/java/org/gnu/atk/Registry.java \
	src/java/org/gnu/atk/Relation.java \
	src/java/org/gnu/atk/RelationSet.java \
	src/java/org/gnu/atk/RelationType.java \
	src/java/org/gnu/atk/Role.java \
	src/java/org/gnu/atk/State.java \
	src/java/org/gnu/atk/StateSet.java \
	src/java/org/gnu/atk/StateType.java \
	src/java/org/gnu/gdk/Atom.java \
	src/java/org/gnu/gdk/AxisUse.java \
	src/java/org/gnu/gdk/Bitmap.java \
	src/java/org/gnu/gdk/ByteOrder.java \
	src/java/org/gnu/gdk/CapStyle.java \
	src/java/org/gnu/gdk/Color.java \
	src/java/org/gnu/gdk/Colormap.java \
	src/java/org/gnu/gdk/Colorspace.java \
	src/java/org/gnu/gdk/CrossingMode.java \
	src/java/org/gnu/gdk/Cursor.java \
	src/java/org/gnu/gdk/CursorType.java \
	src/java/org/gnu/gdk/Device.java \
	src/java/org/gnu/gdk/Dimension.java \
	src/java/org/gnu/gdk/Display.java \
	src/java/org/gnu/gdk/DragAction.java \
	src/java/org/gnu/gdk/DragContext.java \
	src/java/org/gnu/gdk/DragProtocol.java \
	src/java/org/gnu/gdk/Drawable.java \
	src/java/org/gnu/gdk/EventAny.java \
	src/java/org/gnu/gdk/EventButton.java \
	src/java/org/gnu/gdk/EventClient.java \
	src/java/org/gnu/gdk/EventConfigure.java \
	src/java/org/gnu/gdk/EventCrossing.java \
	src/java/org/gnu/gdk/EventDND.java \
	src/java/org/gnu/gdk/EventExpose.java \
	src/java/org/gnu/gdk/EventFocus.java \
	src/java/org/gnu/gdk/Event.java \
	src/java/org/gnu/gdk/EventKey.java \
	src/java/org/gnu/gdk/EventMask.java \
	src/java/org/gnu/gdk/EventMotion.java \
	src/java/org/gnu/gdk/EventNoExpose.java \
	src/java/org/gnu/gdk/EventOwnerChange.java \
	src/java/org/gnu/gdk/EventProperty.java \
	src/java/org/gnu/gdk/EventProximity.java \
	src/java/org/gnu/gdk/EventScroll.java \
	src/java/org/gnu/gdk/EventSelection.java \
	src/java/org/gnu/gdk/EventSetting.java \
	src/java/org/gnu/gdk/EventType.java \
	src/java/org/gnu/gdk/EventVisibility.java \
	src/java/org/gnu/gdk/EventWindowState.java \
	src/java/org/gnu/gdk/ExtensionMode.java \
	src/java/org/gnu/gdk/Fill.java \
	src/java/org/gnu/gdk/FillRule.java \
	src/java/org/gnu/gdk/Function.java \
	src/java/org/gnu/gdk/GC.java \
	src/java/org/gnu/gdk/GCValuesMask.java \
	src/java/org/gnu/gdk/Gdk.java \
	src/java/org/gnu/gdk/Geometry.java \
	src/java/org/gnu/gdk/GrabStatus.java \
	src/java/org/gnu/gdk/Gravity.java \
	src/java/org/gnu/gdk/Image.java \
	src/java/org/gnu/gdk/ImageType.java \
	src/java/org/gnu/gdk/InputCondition.java \
	src/java/org/gnu/gdk/InputMode.java \
	src/java/org/gnu/gdk/InputSource.java \
	src/java/org/gnu/gdk/InterpType.java \
	src/java/org/gnu/gdk/JoinStyle.java \
	src/java/org/gnu/gdk/Keymap.java \
	src/java/org/gnu/gdk/KeymapKey.java \
	src/java/org/gnu/gdk/KeySymbol.java \
	src/java/org/gnu/gdk/LineStyle.java \
	src/java/org/gnu/gdk/ModifierType.java \
	src/java/org/gnu/gdk/NotifyType.java \
	src/java/org/gnu/gdk/OverlapType.java \
	src/java/org/gnu/gdk/PangoAttrEmbossed.java \
	src/java/org/gnu/gdk/PangoAttrStipple.java \
	src/java/org/gnu/gdk/Pango.java \
	src/java/org/gnu/gdk/PixbufAlphaMode.java \
	src/java/org/gnu/gdk/PixbufAnimationIter.java \
	src/java/org/gnu/gdk/PixbufAnimation.java \
	src/java/org/gnu/gdk/PixbufError.java \
	src/java/org/gnu/gdk/PixbufFormat.java \
	src/java/org/gnu/gdk/Pixbuf.java \
	src/java/org/gnu/gdk/PixbufLoader.java \
	src/java/org/gnu/gdk/PixbufRotation.java \
	src/java/org/gnu/gdk/Pixmap.java \
	src/java/org/gnu/gdk/Point.java \
	src/java/org/gnu/gdk/Property.java \
	src/java/org/gnu/gdk/PropertyState.java \
	src/java/org/gnu/gdk/PropMode.java \
	src/java/org/gnu/gdk/Rectangle.java \
	src/java/org/gnu/gdk/Region.java \
	src/java/org/gnu/gdk/RgbCmap.java \
	src/java/org/gnu/gdk/RgbDither.java \
	src/java/org/gnu/gdk/Screen.java \
	src/java/org/gnu/gdk/ScrollDirection.java \
	src/java/org/gnu/gdk/Segment.java \
	src/java/org/gnu/gdk/SettingAction.java \
	src/java/org/gnu/gdk/Span.java \
	src/java/org/gnu/gdk/Status.java \
	src/java/org/gnu/gdk/SubwindowMode.java \
	src/java/org/gnu/gdk/VisibilityState.java \
	src/java/org/gnu/gdk/Visual.java \
	src/java/org/gnu/gdk/VisualType.java \
	src/java/org/gnu/gdk/WindowAttributesType.java \
	src/java/org/gnu/gdk/WindowAttr.java \
	src/java/org/gnu/gdk/WindowClass.java \
	src/java/org/gnu/gdk/WindowEdge.java \
	src/java/org/gnu/gdk/WindowHints.java \
	src/java/org/gnu/gdk/Window.java \
	src/java/org/gnu/gdk/WindowState.java \
	src/java/org/gnu/gdk/WindowTypeException.java \
	src/java/org/gnu/gdk/WindowTypeHint.java \
	src/java/org/gnu/gdk/WindowType.java \
	src/java/org/gnu/gdk/WMDecoration.java \
	src/java/org/gnu/gdk/WMFunction.java \
	src/java/org/gnu/glib/Boxed.java \
	src/java/org/gnu/glib/CustomEvents.java \
	src/java/org/gnu/glib/Enum.java \
	src/java/org/gnu/glib/Error.java \
	src/java/org/gnu/glib/EventMap.java \
	src/java/org/gnu/glib/EventType.java \
	src/java/org/gnu/glib/Fireable.java \
	src/java/org/gnu/glib/Flags.java \
	src/java/org/gnu/glib/GListString.java \
	src/java/org/gnu/glib/GObject.java \
	src/java/org/gnu/glib/Handle32Bits.java \
	src/java/org/gnu/glib/Handle64Bits.java \
	src/java/org/gnu/glib/Handle.java \
	src/java/org/gnu/glib/JGException.java \
	src/java/org/gnu/glib/List.java \
	src/java/org/gnu/glib/ParmFlags.java \
	src/java/org/gnu/glib/PropertyNotificationListener.java \
	src/java/org/gnu/glib/Quark.java \
	src/java/org/gnu/glib/SpawnError.java \
	src/java/org/gnu/glib/Timer.java \
	src/java/org/gnu/glib/TypeInterface.java \
	src/java/org/gnu/glib/Type.java \
	src/java/org/gnu/glib/Value.java \
	src/java/org/gnu/gtk/AboutDialogActivateLinkMethod.java \
	src/java/org/gnu/gtk/AboutDialog.java \
	src/java/org/gnu/gtk/AccelFlags.java \
	src/java/org/gnu/gtk/AccelGroup.java \
	src/java/org/gnu/gtk/AccelKey.java \
	src/java/org/gnu/gtk/AccelLabel.java \
	src/java/org/gnu/gtk/AccelMap.java \
	src/java/org/gnu/gtk/Accessible.java \
	src/java/org/gnu/gtk/ActionEntry.java \
	src/java/org/gnu/gtk/ActionGroup.java \
	src/java/org/gnu/gtk/Action.java \
	src/java/org/gnu/gtk/Adjustment.java \
	src/java/org/gnu/gtk/Alignment.java \
	src/java/org/gnu/gtk/AnchorType.java \
	src/java/org/gnu/gtk/Arrow.java \
	src/java/org/gnu/gtk/ArrowType.java \
	src/java/org/gnu/gtk/AspectFrame.java \
	src/java/org/gnu/gtk/AttachOptions.java \
	src/java/org/gnu/gtk/BindingSet.java \
	src/java/org/gnu/gtk/Bin.java \
	src/java/org/gnu/gtk/Border.java \
	src/java/org/gnu/gtk/Box.java \
	src/java/org/gnu/gtk/ButtonBox.java \
	src/java/org/gnu/gtk/ButtonBoxStyle.java \
	src/java/org/gnu/gtk/Button.java \
	src/java/org/gnu/gtk/ButtonsType.java \
	src/java/org/gnu/gtk/CalendarDisplayOptions.java \
	src/java/org/gnu/gtk/Calendar.java \
	src/java/org/gnu/gtk/CellEditable.java \
	src/java/org/gnu/gtk/CellLayoutHelper.java \
	src/java/org/gnu/gtk/CellLayout.java \
	src/java/org/gnu/gtk/CellRendererAttribute.java \
	src/java/org/gnu/gtk/CellRendererCombo.java \
	src/java/org/gnu/gtk/CellRenderer.java \
	src/java/org/gnu/gtk/CellRendererMode.java \
	src/java/org/gnu/gtk/CellRendererPixbuf.java \
	src/java/org/gnu/gtk/CellRendererProgress.java \
	src/java/org/gnu/gtk/CellRendererState.java \
	src/java/org/gnu/gtk/CellRendererText.java \
	src/java/org/gnu/gtk/CellRendererToggle.java \
	src/java/org/gnu/gtk/CellView.java \
	src/java/org/gnu/gtk/CheckButton.java \
	src/java/org/gnu/gtk/CheckMenuItem.java \
	src/java/org/gnu/gtk/Clipboard.java \
	src/java/org/gnu/gtk/ColorButton.java \
	src/java/org/gnu/gtk/ColorSelectionDialog.java \
	src/java/org/gnu/gtk/ColorSelection.java \
	src/java/org/gnu/gtk/ComboBoxEntry.java \
	src/java/org/gnu/gtk/ComboBox.java \
	src/java/org/gnu/gtk/Combo.java \
	src/java/org/gnu/gtk/Container.java \
	src/java/org/gnu/gtk/CornerType.java \
	src/java/org/gnu/gtk/Curve.java \
	src/java/org/gnu/gtk/CurveType.java \
	src/java/org/gnu/gtk/DataColumnBoolean.java \
	src/java/org/gnu/gtk/DataColumnDouble.java \
	src/java/org/gnu/gtk/DataColumnIconSize.java \
	src/java/org/gnu/gtk/DataColumnInt.java \
	src/java/org/gnu/gtk/DataColumn.java \
	src/java/org/gnu/gtk/DataColumnObject.java \
	src/java/org/gnu/gtk/DataColumnPixbuf.java \
	src/java/org/gnu/gtk/DataColumnStockItem.java \
	src/java/org/gnu/gtk/DataColumnString.java \
	src/java/org/gnu/gtk/DebugFlag.java \
	src/java/org/gnu/gtk/DeleteType.java \
	src/java/org/gnu/gtk/DestDefaults.java \
	src/java/org/gnu/gtk/DialogFlags.java \
	src/java/org/gnu/gtk/Dialog.java \
	src/java/org/gnu/gtk/DirectionType.java \
	src/java/org/gnu/gtk/DrawingArea.java \
	src/java/org/gnu/gtk/EditableHelper.java \
	src/java/org/gnu/gtk/Editable.java \
	src/java/org/gnu/gtk/EntryCompletion.java \
	src/java/org/gnu/gtk/Entry.java \
	src/java/org/gnu/gtk/event/ActionEntryListener.java \
	src/java/org/gnu/gtk/event/AdjustmentEvent.java \
	src/java/org/gnu/gtk/event/AdjustmentListener.java \
	src/java/org/gnu/gtk/EventBox.java \
	src/java/org/gnu/gtk/event/ButtonEvent.java \
	src/java/org/gnu/gtk/event/ButtonListener.java \
	src/java/org/gnu/gtk/event/CalendarEvent.java \
	src/java/org/gnu/gtk/event/CalendarListener.java \
	src/java/org/gnu/gtk/event/CellEditableEvent.java \
	src/java/org/gnu/gtk/event/CellEditableListener.java \
	src/java/org/gnu/gtk/event/CellRendererTextEvent.java \
	src/java/org/gnu/gtk/event/CellRendererTextListener.java \
	src/java/org/gnu/gtk/event/CellRendererToggleEvent.java \
	src/java/org/gnu/gtk/event/CellRendererToggleListener.java \
	src/java/org/gnu/gtk/event/CheckMenuItemEvent.java \
	src/java/org/gnu/gtk/event/CheckMenuItemListener.java \
	src/java/org/gnu/gtk/event/ColorButtonEvent.java \
	src/java/org/gnu/gtk/event/ColorButtonListener.java \
	src/java/org/gnu/gtk/event/ColorSelectionEvent.java \
	src/java/org/gnu/gtk/event/ColorSelectionListener.java \
	src/java/org/gnu/gtk/event/ComboBoxEvent.java \
	src/java/org/gnu/gtk/event/ComboBoxListener.java \
	src/java/org/gnu/gtk/event/ContainerEvent.java \
	src/java/org/gnu/gtk/event/ContainerListener.java \
	src/java/org/gnu/gtk/event/DialogEvent.java \
	src/java/org/gnu/gtk/event/DialogListener.java \
	src/java/org/gnu/gtk/event/DragDestinationListener.java \
	src/java/org/gnu/gtk/event/DragSourceListener.java \
	src/java/org/gnu/gtk/event/EntryCompletionEvent.java \
	src/java/org/gnu/gtk/event/EntryCompletionListener.java \
	src/java/org/gnu/gtk/event/EntryEvent.java \
	src/java/org/gnu/gtk/event/EntryListener.java \
	src/java/org/gnu/gtk/event/ExpanderEvent.java \
	src/java/org/gnu/gtk/event/ExpanderListener.java \
	src/java/org/gnu/gtk/event/ExposeEvent.java \
	src/java/org/gnu/gtk/event/ExposeListener.java \
	src/java/org/gnu/gtk/event/FocusEvent.java \
	src/java/org/gnu/gtk/event/FocusListener.java \
	src/java/org/gnu/gtk/event/FontButtonEvent.java \
	src/java/org/gnu/gtk/event/FontButtonListener.java \
	src/java/org/gnu/gtk/event/GtkEvent.java \
	src/java/org/gnu/gtk/event/HandleBoxEvent.java \
	src/java/org/gnu/gtk/event/HandleBoxListener.java \
	src/java/org/gnu/gtk/event/IconViewEvent.java \
	src/java/org/gnu/gtk/event/IconViewListener.java \
	src/java/org/gnu/gtk/event/ItemEvent.java \
	src/java/org/gnu/gtk/event/ItemListener.java \
	src/java/org/gnu/gtk/event/KeyEvent.java \
	src/java/org/gnu/gtk/event/KeyListener.java \
	src/java/org/gnu/gtk/event/LifeCycleEvent.java \
	src/java/org/gnu/gtk/event/LifeCycleListener.java \
	src/java/org/gnu/gtk/event/MenuItemEvent.java \
	src/java/org/gnu/gtk/event/MenuItemListener.java \
	src/java/org/gnu/gtk/event/MouseEvent.java \
	src/java/org/gnu/gtk/event/MouseListener.java \
	src/java/org/gnu/gtk/event/MouseMotionEvent.java \
	src/java/org/gnu/gtk/event/MouseMotionListener.java \
	src/java/org/gnu/gtk/event/NotebookEvent.java \
	src/java/org/gnu/gtk/event/NotebookListener.java \
	src/java/org/gnu/gtk/event/OptionMenuEvent.java \
	src/java/org/gnu/gtk/event/OptionMenuListener.java \
	src/java/org/gnu/gtk/event/RadioActionEntryListener.java \
	src/java/org/gnu/gtk/event/RangeEvent.java \
	src/java/org/gnu/gtk/event/RangeListener.java \
	src/java/org/gnu/gtk/event/ScaleEvent.java \
	src/java/org/gnu/gtk/event/ScaleListener.java \
	src/java/org/gnu/gtk/event/SpinEvent.java \
	src/java/org/gnu/gtk/event/SpinListener.java \
	src/java/org/gnu/gtk/event/StatusBarEvent.java \
	src/java/org/gnu/gtk/event/StatusBarListener.java \
	src/java/org/gnu/gtk/event/TextBufferEvent.java \
	src/java/org/gnu/gtk/event/TextBufferListener.java \
	src/java/org/gnu/gtk/event/TextViewEvent.java \
	src/java/org/gnu/gtk/event/TextViewListener.java \
	src/java/org/gnu/gtk/event/ToggleActionEntryListener.java \
	src/java/org/gnu/gtk/event/ToggleEvent.java \
	src/java/org/gnu/gtk/event/ToggleListener.java \
	src/java/org/gnu/gtk/event/ToggleToolButtonEvent.java \
	src/java/org/gnu/gtk/event/ToggleToolButtonListener.java \
	src/java/org/gnu/gtk/event/ToolBarEvent.java \
	src/java/org/gnu/gtk/event/ToolBarListener.java \
	src/java/org/gnu/gtk/event/ToolButtonEvent.java \
	src/java/org/gnu/gtk/event/ToolButtonListener.java \
	src/java/org/gnu/gtk/event/TreeModelEvent.java \
	src/java/org/gnu/gtk/event/TreeModelListener.java \
	src/java/org/gnu/gtk/event/TreeSelectionEvent.java \
	src/java/org/gnu/gtk/event/TreeSelectionListener.java \
	src/java/org/gnu/gtk/event/TreeViewColumnEvent.java \
	src/java/org/gnu/gtk/event/TreeViewColumnListener.java \
	src/java/org/gnu/gtk/event/TreeViewEvent.java \
	src/java/org/gnu/gtk/event/TreeViewListener.java \
	src/java/org/gnu/gtk/event/UIManagerEvent.java \
	src/java/org/gnu/gtk/event/UIManagerListener.java \
	src/java/org/gnu/gtk/Expander.java \
	src/java/org/gnu/gtk/ExpanderStyle.java \
	src/java/org/gnu/gtk/FileChooserAction.java \
	src/java/org/gnu/gtk/FileChooserButton.java \
	src/java/org/gnu/gtk/FileChooserDialog.java \
	src/java/org/gnu/gtk/FileChooserError.java \
	src/java/org/gnu/gtk/FileChooserException.java \
	src/java/org/gnu/gtk/FileChooserHelper.java \
	src/java/org/gnu/gtk/FileChooser.java \
	src/java/org/gnu/gtk/FileChooserWidget.java \
	src/java/org/gnu/gtk/FileFilterFlags.java \
	src/java/org/gnu/gtk/FileFilter.java \
	src/java/org/gnu/gtk/FileSelection.java \
	src/java/org/gnu/gtk/Fixed.java \
	src/java/org/gnu/gtk/FontButton.java \
	src/java/org/gnu/gtk/FontSelectionDialog.java \
	src/java/org/gnu/gtk/FontSelection.java \
	src/java/org/gnu/gtk/Frame.java \
	src/java/org/gnu/gtk/GammaCurve.java \
	src/java/org/gnu/gtk/Gtk.java \
	src/java/org/gnu/gtk/GtkObject.java \
	src/java/org/gnu/gtk/GtkStockItem.java \
	src/java/org/gnu/gtk/HandleBox.java \
	src/java/org/gnu/gtk/HBox.java \
	src/java/org/gnu/gtk/HButtonBox.java \
	src/java/org/gnu/gtk/HPaned.java \
	src/java/org/gnu/gtk/HRuler.java \
	src/java/org/gnu/gtk/HScale.java \
	src/java/org/gnu/gtk/HScrollBar.java \
	src/java/org/gnu/gtk/HSeparator.java \
	src/java/org/gnu/gtk/IconFactory.java \
	src/java/org/gnu/gtk/IconInfo.java \
	src/java/org/gnu/gtk/IconLookupFlags.java \
	src/java/org/gnu/gtk/IconSet.java \
	src/java/org/gnu/gtk/IconSize.java \
	src/java/org/gnu/gtk/IconSource.java \
	src/java/org/gnu/gtk/IconTheme.java \
	src/java/org/gnu/gtk/IconView.java \
	src/java/org/gnu/gtk/ImageAnimationData.java \
	src/java/org/gnu/gtk/ImageIconSetData.java \
	src/java/org/gnu/gtk/ImageImageData.java \
	src/java/org/gnu/gtk/Image.java \
	src/java/org/gnu/gtk/ImageMenuItem.java \
	src/java/org/gnu/gtk/ImagePixbufData.java \
	src/java/org/gnu/gtk/ImagePixmapData.java \
	src/java/org/gnu/gtk/ImageStockData.java \
	src/java/org/gnu/gtk/ImageType.java \
	src/java/org/gnu/gtk/IMContext.java \
	src/java/org/gnu/gtk/IMContextSimple.java \
	src/java/org/gnu/gtk/IMMulticontext.java \
	src/java/org/gnu/gtk/InputDialog.java \
	src/java/org/gnu/gtk/Invisible.java \
	src/java/org/gnu/gtk/ItemFactoryEntry.java \
	src/java/org/gnu/gtk/ItemFactory.java \
	src/java/org/gnu/gtk/Item.java \
	src/java/org/gnu/gtk/Justification.java \
	src/java/org/gnu/gtk/KeySnoopMethod.java \
	src/java/org/gnu/gtk/Label.java \
	src/java/org/gnu/gtk/Layout.java \
	src/java/org/gnu/gtk/ListStore.java \
	src/java/org/gnu/gtk/MenuBar.java \
	src/java/org/gnu/gtk/MenuDirectionType.java \
	src/java/org/gnu/gtk/MenuFactoryType.java \
	src/java/org/gnu/gtk/MenuItem.java \
	src/java/org/gnu/gtk/Menu.java \
	src/java/org/gnu/gtk/MenuShell.java \
	src/java/org/gnu/gtk/MenuToolButton.java \
	src/java/org/gnu/gtk/MessageDialog.java \
	src/java/org/gnu/gtk/MessageType.java \
	src/java/org/gnu/gtk/MetricType.java \
	src/java/org/gnu/gtk/Misc.java \
	src/java/org/gnu/gtk/MovementStep.java \
	src/java/org/gnu/gtk/Notebook.java \
	src/java/org/gnu/gtk/ObjectFlags.java \
	src/java/org/gnu/gtk/OptionMenu.java \
	src/java/org/gnu/gtk/Orientation.java \
	src/java/org/gnu/gtk/PackType.java \
	src/java/org/gnu/gtk/Paned.java \
	src/java/org/gnu/gtk/PathPriorityType.java \
	src/java/org/gnu/gtk/PathType.java \
	src/java/org/gnu/gtk/Plug.java \
	src/java/org/gnu/gtk/PolicyType.java \
	src/java/org/gnu/gtk/PositionType.java \
	src/java/org/gnu/gtk/ProgressBar.java \
	src/java/org/gnu/gtk/ProgressBarOrientation.java \
	src/java/org/gnu/gtk/ProgressBarStyle.java \
	src/java/org/gnu/gtk/Progress.java \
	src/java/org/gnu/gtk/RadioActionEntry.java \
	src/java/org/gnu/gtk/RadioAction.java \
	src/java/org/gnu/gtk/RadioButton.java \
	src/java/org/gnu/gtk/RadioMenuItem.java \
	src/java/org/gnu/gtk/RadioToolButton.java \
	src/java/org/gnu/gtk/Range.java \
	src/java/org/gnu/gtk/RcFlags.java \
	src/java/org/gnu/gtk/Rc.java \
	src/java/org/gnu/gtk/RcProperty.java \
	src/java/org/gnu/gtk/RcStyle.java \
	src/java/org/gnu/gtk/RcTokenType.java \
	src/java/org/gnu/gtk/ReliefStyle.java \
	src/java/org/gnu/gtk/Requisition.java \
	src/java/org/gnu/gtk/ResizeMode.java \
	src/java/org/gnu/gtk/ResponseType.java \
	src/java/org/gnu/gtk/Ruler.java \
	src/java/org/gnu/gtk/Scale.java \
	src/java/org/gnu/gtk/ScrollBar.java \
	src/java/org/gnu/gtk/ScrolledWindow.java \
	src/java/org/gnu/gtk/ScrollType.java \
	src/java/org/gnu/gtk/SelectionData.java \
	src/java/org/gnu/gtk/SelectionMode.java \
	src/java/org/gnu/gtk/Separator.java \
	src/java/org/gnu/gtk/SeparatorMenuItem.java \
	src/java/org/gnu/gtk/SeparatorToolItem.java \
	src/java/org/gnu/gtk/Settings.java \
	src/java/org/gnu/gtk/ShadowType.java \
	src/java/org/gnu/gtk/SideType.java \
	src/java/org/gnu/gtk/SignalRunType.java \
	src/java/org/gnu/gtk/SimpleList.java \
	src/java/org/gnu/gtk/SizeGroup.java \
	src/java/org/gnu/gtk/SizeGroupMode.java \
	src/java/org/gnu/gtk/SortType.java \
	src/java/org/gnu/gtk/SpinButton.java \
	src/java/org/gnu/gtk/SpinButtonUpdatePolicy.java \
	src/java/org/gnu/gtk/SpinType.java \
	src/java/org/gnu/gtk/StateType.java \
	src/java/org/gnu/gtk/StatusBar.java \
	src/java/org/gnu/gtk/Style.java \
	src/java/org/gnu/gtk/SubmenuDirection.java \
	src/java/org/gnu/gtk/SubmenuPlacement.java \
	src/java/org/gnu/gtk/Table.java \
	src/java/org/gnu/gtk/TargetEntry.java \
	src/java/org/gnu/gtk/TargetFlags.java \
	src/java/org/gnu/gtk/TearoffMenuItem.java \
	src/java/org/gnu/gtk/TextAppearance.java \
	src/java/org/gnu/gtk/TextAttributes.java \
	src/java/org/gnu/gtk/TextBuffer.java \
	src/java/org/gnu/gtk/TextChildAnchor.java \
	src/java/org/gnu/gtk/TextDirection.java \
	src/java/org/gnu/gtk/TextIter.java \
	src/java/org/gnu/gtk/TextLineData.java \
	src/java/org/gnu/gtk/TextLine.java \
	src/java/org/gnu/gtk/TextMark.java \
	src/java/org/gnu/gtk/TextSearchFlags.java \
	src/java/org/gnu/gtk/TextTag.java \
	src/java/org/gnu/gtk/TextTagTable.java \
	src/java/org/gnu/gtk/TextView.java \
	src/java/org/gnu/gtk/TextWindowType.java \
	src/java/org/gnu/gtk/ToggleActionEntry.java \
	src/java/org/gnu/gtk/ToggleAction.java \
	src/java/org/gnu/gtk/ToggleButton.java \
	src/java/org/gnu/gtk/ToggleToolButton.java \
	src/java/org/gnu/gtk/ToolBarChildType.java \
	src/java/org/gnu/gtk/ToolBar.java \
	src/java/org/gnu/gtk/ToolBarSpaceStyle.java \
	src/java/org/gnu/gtk/ToolBarStyle.java \
	src/java/org/gnu/gtk/ToolButton.java \
	src/java/org/gnu/gtk/ToolItem.java \
	src/java/org/gnu/gtk/ToolTipsData.java \
	src/java/org/gnu/gtk/ToolTips.java \
	src/java/org/gnu/gtk/TreeDragDest.java \
	src/java/org/gnu/gtk/TreeDragDestListener.java \
	src/java/org/gnu/gtk/TreeDragSource.java \
	src/java/org/gnu/gtk/TreeDragSourceListener.java \
	src/java/org/gnu/gtk/TreeIterComparison.java \
	src/java/org/gnu/gtk/TreeIter.java \
	src/java/org/gnu/gtk/TreeModelFilter.java \
	src/java/org/gnu/gtk/TreeModelFilterVisibleMethod.java \
	src/java/org/gnu/gtk/TreeModel.java \
	src/java/org/gnu/gtk/TreeModelSort.java \
	src/java/org/gnu/gtk/TreePath.java \
	src/java/org/gnu/gtk/TreeSelectionForEach.java \
	src/java/org/gnu/gtk/TreeSelection.java \
	src/java/org/gnu/gtk/TreeSortableHelper.java \
	src/java/org/gnu/gtk/TreeSortable.java \
	src/java/org/gnu/gtk/TreeStore.java \
	src/java/org/gnu/gtk/TreeViewColumnDrop.java \
	src/java/org/gnu/gtk/TreeViewColumn.java \
	src/java/org/gnu/gtk/TreeViewColumnSizing.java \
	src/java/org/gnu/gtk/TreeViewDropPosition.java \
	src/java/org/gnu/gtk/TreeView.java \
	src/java/org/gnu/gtk/TreeViewRowSeparatorMethod.java \
	src/java/org/gnu/gtk/UIManagerItemType.java \
	src/java/org/gnu/gtk/UIManager.java \
	src/java/org/gnu/gtk/UpdateType.java \
	src/java/org/gnu/gtk/VBox.java \
	src/java/org/gnu/gtk/VButtonBox.java \
	src/java/org/gnu/gtk/Viewport.java \
	src/java/org/gnu/gtk/Visibility.java \
	src/java/org/gnu/gtk/VPaned.java \
	src/java/org/gnu/gtk/VRuler.java \
	src/java/org/gnu/gtk/VScale.java \
	src/java/org/gnu/gtk/VScrollBar.java \
	src/java/org/gnu/gtk/VSeparator.java \
	src/java/org/gnu/gtk/WidgetAuxInfo.java \
	src/java/org/gnu/gtk/WidgetFlags.java \
	src/java/org/gnu/gtk/WidgetHelpType.java \
	src/java/org/gnu/gtk/Widget.java \
	src/java/org/gnu/gtk/WindowGroup.java \
	src/java/org/gnu/gtk/Window.java \
	src/java/org/gnu/gtk/WindowPosition.java \
	src/java/org/gnu/gtk/WindowType.java \
	src/java/org/gnu/gtk/WrapMode.java \
	src/java/org/gnu/pango/Alignment.java \
	src/java/org/gnu/pango/AttrColor.java \
	src/java/org/gnu/pango/AttrFloat.java \
	src/java/org/gnu/pango/AttrFontDesc.java \
	src/java/org/gnu/pango/Attribute.java \
	src/java/org/gnu/pango/AttrInt.java \
	src/java/org/gnu/pango/AttrIterator.java \
	src/java/org/gnu/pango/AttrLanguage.java \
	src/java/org/gnu/pango/AttrList.java \
	src/java/org/gnu/pango/AttrShape.java \
	src/java/org/gnu/pango/AttrString.java \
	src/java/org/gnu/pango/AttrType.java \
	src/java/org/gnu/pango/Color.java \
	src/java/org/gnu/pango/Context.java \
	src/java/org/gnu/pango/Coverage.java \
	src/java/org/gnu/pango/CoverageLevel.java \
	src/java/org/gnu/pango/Direction.java \
	src/java/org/gnu/pango/EllipsizeMode.java \
	src/java/org/gnu/pango/FontDescription.java \
	src/java/org/gnu/pango/FontFace.java \
	src/java/org/gnu/pango/FontFamily.java \
	src/java/org/gnu/pango/Font.java \
	src/java/org/gnu/pango/FontMask.java \
	src/java/org/gnu/pango/FontMetrics.java \
	src/java/org/gnu/pango/GlyphString.java \
	src/java/org/gnu/pango/Language.java \
	src/java/org/gnu/pango/Layout.java \
	src/java/org/gnu/pango/LayoutLine.java \
	src/java/org/gnu/pango/Rectangle.java \
	src/java/org/gnu/pango/Scale.java \
	src/java/org/gnu/pango/Stretch.java \
	src/java/org/gnu/pango/Style.java \
	src/java/org/gnu/pango/TabAlign.java \
	src/java/org/gnu/pango/TabArray.java \
	src/java/org/gnu/pango/Underline.java \
	src/java/org/gnu/pango/Variant.java \
	src/java/org/gnu/pango/Weight.java \
	src/java/org/gnu/pango/WrapMode.java

jni_gtk_source_files = \
	src/jni/jg_jnu.c \
	src/jni/org_gnu_atk_AtkObject.c \
	src/jni/org_gnu_atk_Hyperlink.c \
	src/jni/org_gnu_atk_ObjectFactory.c \
	src/jni/org_gnu_atk_Registry.c \
	src/jni/org_gnu_atk_Relation.c \
	src/jni/org_gnu_atk_RelationSet.c \
	src/jni/org_gnu_atk_RelationType.c \
	src/jni/org_gnu_atk_State.c \
	src/jni/org_gnu_atk_StateSet.c \
	src/jni/org_gnu_atk_StateType.c \
	src/jni/org_gnu_gdk_Atom.c \
	src/jni/org_gnu_gdk_Bitmap.c \
	src/jni/org_gnu_gdk_Color.c \
	src/jni/org_gnu_gdk_Colormap.c \
	src/jni/org_gnu_gdk_Cursor.c \
	src/jni/org_gnu_gdk_Device.c \
	src/jni/org_gnu_gdk_Display.c \
	src/jni/org_gnu_gdk_DragContext.c \
	src/jni/org_gnu_gdk_Drawable.c \
	src/jni/org_gnu_gdk_EventAny.c \
	src/jni/org_gnu_gdk_EventButton.c \
	src/jni/org_gnu_gdk_Event.c \
	src/jni/org_gnu_gdk_EventClient.c \
	src/jni/org_gnu_gdk_EventConfigure.c \
	src/jni/org_gnu_gdk_EventCrossing.c \
	src/jni/org_gnu_gdk_EventDND.c \
	src/jni/org_gnu_gdk_EventExpose.c \
	src/jni/org_gnu_gdk_EventFocus.c \
	src/jni/org_gnu_gdk_EventKey.c \
	src/jni/org_gnu_gdk_EventMotion.c \
	src/jni/org_gnu_gdk_EventNoExpose.c \
	src/jni/org_gnu_gdk_EventOwnerChange.c \
	src/jni/org_gnu_gdk_EventProperty.c \
	src/jni/org_gnu_gdk_EventProximity.c \
	src/jni/org_gnu_gdk_EventScroll.c \
	src/jni/org_gnu_gdk_EventSelection.c \
	src/jni/org_gnu_gdk_EventSetting.c \
	src/jni/org_gnu_gdk_EventVisibility.c \
	src/jni/org_gnu_gdk_EventWindowState.c \
	src/jni/org_gnu_gdk_GC.c \
	src/jni/org_gnu_gdk_Gdk.c \
	src/jni/org_gnu_gdk_Geometry.c \
	src/jni/org_gnu_gdk_Image.c \
	src/jni/org_gnu_gdk_Keymap.c \
	src/jni/org_gnu_gdk_KeymapKey.c \
	src/jni/org_gnu_gdk_PangoAttrEmbossed.c \
	src/jni/org_gnu_gdk_PangoAttrStipple.c \
	src/jni/org_gnu_gdk_Pango.c \
	src/jni/org_gnu_gdk_PixbufAnimation.c \
	src/jni/org_gnu_gdk_PixbufAnimationIter.c \
	src/jni/org_gnu_gdk_Pixbuf.c \
	src/jni/org_gnu_gdk_PixbufFormat.c \
	src/jni/org_gnu_gdk_PixbufLoader.c \
	src/jni/org_gnu_gdk_Pixmap.c \
	src/jni/org_gnu_gdk_Point.c \
	src/jni/org_gnu_gdk_Property.c \
	src/jni/org_gnu_gdk_Rectangle.c \
	src/jni/org_gnu_gdk_Region.c \
	src/jni/org_gnu_gdk_RgbCmap.c \
	src/jni/org_gnu_gdk_Screen.c \
	src/jni/org_gnu_gdk_Segment.c \
	src/jni/org_gnu_gdk_Span.c \
	src/jni/org_gnu_gdk_Visual.c \
	src/jni/org_gnu_gdk_WindowAttr.c \
	src/jni/org_gnu_gdk_Window.c \
	src/jni/org_gnu_glib_CustomEvents.c \
	src/jni/org_gnu_glib_Error.c \
	src/jni/org_gnu_glib_GListString.c \
	src/jni/org_gnu_glib_GObject.c \
	src/jni/org_gnu_glib_List.c \
	src/jni/org_gnu_glib_Quark.c \
	src/jni/org_gnu_glib_Timer.c \
	src/jni/org_gnu_glib_Type.c \
	src/jni/org_gnu_glib_Value.c \
	src/jni/org_gnu_gtk_AboutDialog.c \
	src/jni/org_gnu_gtk_AccelGroup.c \
	src/jni/org_gnu_gtk_AccelKey.c \
	src/jni/org_gnu_gtk_AccelLabel.c \
	src/jni/org_gnu_gtk_AccelMap.c \
	src/jni/org_gnu_gtk_Accessible.c \
	src/jni/org_gnu_gtk_Action.c \
	src/jni/org_gnu_gtk_ActionEntry.c \
	src/jni/org_gnu_gtk_ActionGroup.c \
	src/jni/org_gnu_gtk_Adjustment.c \
	src/jni/org_gnu_gtk_Alignment.c \
	src/jni/org_gnu_gtk_Arrow.c \
	src/jni/org_gnu_gtk_AspectFrame.c \
	src/jni/org_gnu_gtk_Bin.c \
	src/jni/org_gnu_gtk_BindingSet.c \
	src/jni/org_gnu_gtk_Border.c \
	src/jni/org_gnu_gtk_Box.c \
	src/jni/org_gnu_gtk_ButtonBox.c \
	src/jni/org_gnu_gtk_Button.c \
	src/jni/org_gnu_gtk_Calendar.c \
	src/jni/org_gnu_gtk_CellEditable.c \
	src/jni/org_gnu_gtk_CellLayoutHelper.c \
	src/jni/org_gnu_gtk_CellRenderer.c \
	src/jni/org_gnu_gtk_CellRendererCombo.c \
	src/jni/org_gnu_gtk_CellRendererPixbuf.c \
	src/jni/org_gnu_gtk_CellRendererProgress.c \
	src/jni/org_gnu_gtk_CellRendererText.c \
	src/jni/org_gnu_gtk_CellRendererToggle.c \
	src/jni/org_gnu_gtk_CellView.c \
	src/jni/org_gnu_gtk_CheckButton.c \
	src/jni/org_gnu_gtk_CheckMenuItem.c \
	src/jni/org_gnu_gtk_Clipboard.c \
	src/jni/org_gnu_gtk_ColorButton.c \
	src/jni/org_gnu_gtk_ColorSelection.c \
	src/jni/org_gnu_gtk_ColorSelectionDialog.c \
	src/jni/org_gnu_gtk_ComboBox.c \
	src/jni/org_gnu_gtk_ComboBoxEntry.c \
	src/jni/org_gnu_gtk_Combo.c \
	src/jni/org_gnu_gtk_Container.c \
	src/jni/org_gnu_gtk_Curve.c \
	src/jni/org_gnu_gtk_Dialog.c \
	src/jni/org_gnu_gtk_DrawingArea.c \
	src/jni/org_gnu_gtk_EditableHelpers.c \
	src/jni/org_gnu_gtk_Entry.c \
	src/jni/org_gnu_gtk_EntryCompletion.c \
	src/jni/org_gnu_gtk_EventBox.c \
	src/jni/org_gnu_gtk_Expander.c \
	src/jni/org_gnu_gtk_FileChooserButton.c \
	src/jni/org_gnu_gtk_FileChooserDialog.c \
	src/jni/org_gnu_gtk_FileChooserHelper.c \
	src/jni/org_gnu_gtk_FileChooserWidget.c \
	src/jni/org_gnu_gtk_FileFilter.c \
	src/jni/org_gnu_gtk_FileSelection.c \
	src/jni/org_gnu_gtk_Fixed.c \
	src/jni/org_gnu_gtk_FontButton.c \
	src/jni/org_gnu_gtk_FontSelection.c \
	src/jni/org_gnu_gtk_FontSelectionDialog.c \
	src/jni/org_gnu_gtk_Frame.c \
	src/jni/org_gnu_gtk_GammaCurve.c \
	src/jni/org_gnu_gtk_Gtk.c \
	src/jni/org_gnu_gtk_GtkObject.c \
	src/jni/org_gnu_gtk_HandleBox.c \
	src/jni/org_gnu_gtk_HBox.c \
	src/jni/org_gnu_gtk_HButtonBox.c \
	src/jni/org_gnu_gtk_HPaned.c \
	src/jni/org_gnu_gtk_HRuler.c \
	src/jni/org_gnu_gtk_HScale.c \
	src/jni/org_gnu_gtk_HScrollBar.c \
	src/jni/org_gnu_gtk_HSeparator.c \
	src/jni/org_gnu_gtk_IconFactory.c \
	src/jni/org_gnu_gtk_IconInfo.c \
	src/jni/org_gnu_gtk_IconSet.c \
	src/jni/org_gnu_gtk_IconSize.c \
	src/jni/org_gnu_gtk_IconSource.c \
	src/jni/org_gnu_gtk_IconTheme.c \
	src/jni/org_gnu_gtk_IconView.c \
	src/jni/org_gnu_gtk_Image.c \
	src/jni/org_gnu_gtk_ImageMenuItem.c \
	src/jni/org_gnu_gtk_IMContext.c \
	src/jni/org_gnu_gtk_IMContextSimple.c \
	src/jni/org_gnu_gtk_IMMulticontext.c \
	src/jni/org_gnu_gtk_InputDialog.c \
	src/jni/org_gnu_gtk_Invisible.c \
	src/jni/org_gnu_gtk_Item.c \
	src/jni/org_gnu_gtk_ItemFactory.c \
	src/jni/org_gnu_gtk_ItemFactoryEntry.c \
	src/jni/org_gnu_gtk_Label.c \
	src/jni/org_gnu_gtk_Layout.c \
	src/jni/org_gnu_gtk_ListStore.c \
	src/jni/org_gnu_gtk_MenuBar.c \
	src/jni/org_gnu_gtk_Menu.c \
	src/jni/org_gnu_gtk_MenuItem.c \
	src/jni/org_gnu_gtk_MenuShell.c \
	src/jni/org_gnu_gtk_MenuToolButton.c \
	src/jni/org_gnu_gtk_MessageDialog.c \
	src/jni/org_gnu_gtk_Misc.c \
	src/jni/org_gnu_gtk_Notebook.c \
	src/jni/org_gnu_gtk_OptionMenu.c \
	src/jni/org_gnu_gtk_Paned.c \
	src/jni/org_gnu_gtk_Plug.c \
	src/jni/org_gnu_gtk_ProgressBar.c \
	src/jni/org_gnu_gtk_Progress.c \
	src/jni/org_gnu_gtk_RadioAction.c \
	src/jni/org_gnu_gtk_RadioActionEntry.c \
	src/jni/org_gnu_gtk_RadioButton.c \
	src/jni/org_gnu_gtk_RadioMenuItem.c \
	src/jni/org_gnu_gtk_RadioToolButton.c \
	src/jni/org_gnu_gtk_Range.c \
	src/jni/org_gnu_gtk_Rc.c \
	src/jni/org_gnu_gtk_RcStyle.c \
	src/jni/org_gnu_gtk_Requisition.c \
	src/jni/org_gnu_gtk_Ruler.c \
	src/jni/org_gnu_gtk_Scale.c \
	src/jni/org_gnu_gtk_ScrollBar.c \
	src/jni/org_gnu_gtk_ScrolledWindow.c \
	src/jni/org_gnu_gtk_SelectionData.c \
	src/jni/org_gnu_gtk_Separator.c \
	src/jni/org_gnu_gtk_SeparatorMenuItem.c \
	src/jni/org_gnu_gtk_SeparatorToolItem.c \
	src/jni/org_gnu_gtk_Settings.c \
	src/jni/org_gnu_gtk_SizeGroup.c \
	src/jni/org_gnu_gtk_SpinButton.c \
	src/jni/org_gnu_gtk_StatusBar.c \
	src/jni/org_gnu_gtk_Style.c \
	src/jni/org_gnu_gtk_Table.c \
	src/jni/org_gnu_gtk_TargetEntry.c \
	src/jni/org_gnu_gtk_TearoffMenuItem.c \
	src/jni/org_gnu_gtk_TextAppearance.c \
	src/jni/org_gnu_gtk_TextAttributes.c \
	src/jni/org_gnu_gtk_TextBuffer.c \
	src/jni/org_gnu_gtk_TextChildAnchor.c \
	src/jni/org_gnu_gtk_TextIter.c \
	src/jni/org_gnu_gtk_TextMark.c \
	src/jni/org_gnu_gtk_TextTag.c \
	src/jni/org_gnu_gtk_TextTagTable.c \
	src/jni/org_gnu_gtk_TextView.c \
	src/jni/org_gnu_gtk_ToggleAction.c \
	src/jni/org_gnu_gtk_ToggleActionEntry.c \
	src/jni/org_gnu_gtk_ToggleButton.c \
	src/jni/org_gnu_gtk_ToggleToolButton.c \
	src/jni/org_gnu_gtk_ToolBar.c \
	src/jni/org_gnu_gtk_ToolButton.c \
	src/jni/org_gnu_gtk_ToolItem.c \
	src/jni/org_gnu_gtk_ToolTips.c \
	src/jni/org_gnu_gtk_ToolTipsData.c \
	src/jni/org_gnu_gtk_TreeIter.c \
	src/jni/org_gnu_gtk_TreeModel.c \
	src/jni/org_gnu_gtk_TreeModelFilter.c \
	src/jni/org_gnu_gtk_TreeModelSort.c \
	src/jni/org_gnu_gtk_TreePath.c \
	src/jni/org_gnu_gtk_TreeSelection.c \
	src/jni/org_gnu_gtk_TreeSortableHelper.c \
	src/jni/org_gnu_gtk_TreeStore.c \
	src/jni/org_gnu_gtk_TreeView.c \
	src/jni/org_gnu_gtk_TreeViewColumn.c \
	src/jni/org_gnu_gtk_UIManager.c \
	src/jni/org_gnu_gtk_VBox.c \
	src/jni/org_gnu_gtk_VButtonBox.c \
	src/jni/org_gnu_gtk_Viewport.c \
	src/jni/org_gnu_gtk_Visibility.c \
	src/jni/org_gnu_gtk_VPaned.c \
	src/jni/org_gnu_gtk_VRuler.c \
	src/jni/org_gnu_gtk_VScale.c \
	src/jni/org_gnu_gtk_VScrollBar.c \
	src/jni/org_gnu_gtk_VSeparator.c \
	src/jni/org_gnu_gtk_WidgetAuxInfo.c \
	src/jni/org_gnu_gtk_Widget.c \
	src/jni/org_gnu_gtk_Window.c \
	src/jni/org_gnu_gtk_WindowGroup.c \
	src/jni/org_gnu_pango_AttrColor.c \
	src/jni/org_gnu_pango_AttrFloat.c \
	src/jni/org_gnu_pango_AttrFontDesc.c \
	src/jni/org_gnu_pango_Attribute.c \
	src/jni/org_gnu_pango_AttrInt.c \
	src/jni/org_gnu_pango_AttrIterator.c \
	src/jni/org_gnu_pango_AttrLanguage.c \
	src/jni/org_gnu_pango_AttrList.c \
	src/jni/org_gnu_pango_AttrShape.c \
	src/jni/org_gnu_pango_AttrString.c \
	src/jni/org_gnu_pango_Color.c \
	src/jni/org_gnu_pango_Context.c \
	src/jni/org_gnu_pango_Coverage.c \
	src/jni/org_gnu_pango_Font.c \
	src/jni/org_gnu_pango_FontDescription.c \
	src/jni/org_gnu_pango_FontFace.c \
	src/jni/org_gnu_pango_FontFamily.c \
	src/jni/org_gnu_pango_FontMetrics.c \
	src/jni/org_gnu_pango_GlyphString.c \
	src/jni/org_gnu_pango_Language.c \
	src/jni/org_gnu_pango_Layout.c \
	src/jni/org_gnu_pango_LayoutLine.c \
	src/jni/org_gnu_pango_Rectangle.c \
	src/jni/org_gnu_pango_TabArray.c

examples = \
	aboutdialog \
	alignment \
	application \
	aspectframe \
	base \
	buttonbox \
	buttons \
	calendar \
	checkbutton \
	combobox \
	dataTable \
	draganddrop \
	drawingAreaTest \
	editor \
	entry \
	entrycompletion \
	expander \
	filechooser \
	fileselector \
	fixed \
	frame \
	image \
	invisible \
	notebook \
	packbox \
	paned \
	progressbar \
	radiobuttons \
	rangewidgets \
	scale \
	scrolledwin \
	spinbutton \
	statusbar \
	stockicons \
	table \
	testgtk \
	TestTree \
	text \
	textbuffer \
	tree \
	treestore \
	uimanager

example_files = \
	doc/examples/aboutdialog/AboutDialogExample.java \
	doc/examples/aboutdialog/java-gnome.png \
	doc/examples/alignment/AlignmentExample.java \
	doc/examples/application/Application.java \
	doc/examples/aspectframe/aspectframe.java \
	doc/examples/base/base.java \
	doc/examples/buttonbox/ButtonBoxes.java \
	doc/examples/buttons/ButtonEvents.java \
	doc/examples/buttons/Buttons.java \
	doc/examples/buttons/info.xpm \
	doc/examples/calendar/CalendarExample.java \
	doc/examples/checkbutton/CheckButtonExample.java \
	doc/examples/combobox/ComboBoxExample.java \
	doc/examples/dataTable/TableExample.java \
	doc/examples/draganddrop/DnDExample1.java \
	doc/examples/draganddrop/DnDExample3.java \
	doc/examples/drawingAreaTest/Test.java \
	doc/examples/editor/Editor.java \
	doc/examples/entrycompletion/EntryCompletionExample.java \
	doc/examples/entry/EntryDemo.java \
	doc/examples/expander/SimpleExpander.java \
	doc/examples/filechooser/FileChooserExample.java \
	doc/examples/fileselector/FileSelectorDemo.java \
	doc/examples/fixed/FixedExample.java \
	doc/examples/frame/Frame.java \
	doc/examples/image/ImageTest.java \
	doc/examples/image/test.xpm \
	doc/examples/invisible/InvisibleExample.java \
	doc/examples/notebook/NotebookExample.java \
	doc/examples/packbox/Packbox.java \
	doc/examples/paned/PanedExample.java \
	doc/examples/progressbar/ProgressBarTest.java \
	doc/examples/radiobuttons/Radiobuttons.java \
	doc/examples/rangewidgets/RangeWidgets.java \
	doc/examples/runExample.sh.in \
	doc/examples/scale/ScalesExample.java \
	doc/examples/scrolledwin/ScrolledWin.java \
	doc/examples/spinbutton/Spinbutton.java \
	doc/examples/statusbar/StatusBarExample.java \
	doc/examples/stockicons/GtkStockIcons.java \
	doc/examples/table/TableExample.java \
	doc/examples/testgtk/TestGTK.java \
	doc/examples/testgtk/test.xpm \
	doc/examples/TestTree/TestTree.java \
	doc/examples/textbuffer/gtk-logo-rgb.gif \
	doc/examples/textbuffer/TextBuffer.java \
	doc/examples/text/Text.java \
	doc/examples/treestore/TreeStoreExample.java \
	doc/examples/tree/test.xpm \
	doc/examples/tree/TreeExample.java \
	doc/examples/uimanager/UIManagerExample.java

if BUILD_GCJ
libgtkjava_la_SOURCES = $(java_gtk_source_files)
nodist_libgtkjava_la_SOURCES = src/java/org/gnu/glib/Config.java
libgtkjava_la_GCJFLAGS = -fjni -I$(srcdir)/src/java -Isrc/java
libgtkjava_la_LDFLAGS = -release $(gtkapiversion)
endif

libgtkjni_la_SOURCES = $(jni_gtk_source_files) src/jni/jg_jnu.h
libgtkjni_la_CFLAGS = $(GTK_CFLAGS) $(PLATFORM_CFLAGS) $(JNI_INCLUDES)
libgtkjni_la_LDFLAGS = $(GTK_LIBS) $(PLATFORM_LDFLAGS) -no-undefined -release $(gtkapiversion)


# automake should support generating versioned jars
gtk_jardir = $(jardir)
gtk_jar_DATA = gtk$(gtkapiversion).jar

gtk_jar_class_files = $(java_gtk_source_files:.java=.class)

$(gtk_jar_class_files): %.class: %.java
	$(JAVAC) -classpath "src/java$(PLATFORM_CLASSPATH_SEPARATOR)$(srcdir)/src/java" -d src/java $<

# all_gtk_jar_class_files includes inner-class generated .class files
# the sed command protects dollar signs in file names from shell expansion
all_gtk_jar_class_files = $(shell find src/java -name '*.class' | sed 's%\$$%\\$$%g')

gtk$(gtkapiversion).jar: $(gtk_jar_class_files)
	$(JAR) cf $@ $(patsubst src/java/%.class,-C src/java %.class,$(all_gtk_jar_class_files))

# install the jg_jnu.h header file - needed by other bindings
jgjnudir = $(includedir)/libgtk-java
jgjnu_DATA = src/jni/jg_jnu.h

# install pkg-config file
pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = gtk2-java.pc

# install the macros used by other java-gnome packages
jgmacrodir = $(datadir)/libgtk-java/macros
jgmacro_DATA = \
	macros/jg_gtk_java.m4 \
	macros/jg_gnome_java.m4 \
	macros/jg_common.m4 \
	macros/jg_check_nativecompile.m4 \
	macros/am_path_gcj.m4 \
	macros/am_path_docbook.m4 \
	macros/ac_prog_javadoc.m4 \
	macros/ac_prog_javac_works.m4 \
	macros/ac_prog_javac.m4 \
	macros/ac_prog_jar.m4

# install examples script
exampledir = $(datadir)/doc/libgtk-java-$(VERSION)/examples
example_SCRIPTS = doc/examples/runExample.sh
example_DATA = doc/examples/runExample.sh

# build api docs
apidir = $(datadir)/doc/libgtk-java-$(VERSION)/api

if BUILD_JAVADOC
all-local: $(top_builddir)/doc-stamp
else
all-local:
endif

if BUILD_JAVADOC
doc-stamp: $(java_gtk_source_files)
	$(JAVADOC) \
		-d doc/api \
		$(JAVADOC_OPTIONS) \
		-sourcepath $(srcdir)/src/java \
		-windowtitle "Java-Gnome $(VERSION) API Reference" \
		-doctitle "Java-Gnome $(VERSION) API Reference" \
		-footer "$(JAVADOC_FOOTER)" \
		org.gnu.glib \
		org.gnu.pango \
		org.gnu.atk \
		org.gnu.gdk \
		org.gnu.gtk \
		org.gnu.gtk.event
	touch doc-stamp
else
doc-stamp:
	touch doc-stamp
endif

# install other docs
docdir = $(datadir)/doc/libgtk-java-$(VERSION)
if HAVE_DOCBOOK
doc_DATA = doc/FAQ.html $(srcdir)/AUTHORS $(srcdir)/COPYING \
	$(srcdir)/NEWS $(srcdir)/README $(srcdir)/THANKS
else
doc_DATA = $(srcdir)/AUTHORS $(srcdir)/COPYING \
	$(srcdir)/NEWS $(srcdir)/README $(srcdir)/THANKS
endif

# build faq
doc/FAQ.html: doc/FAQ.sgml
	$(DOCBOOK) -o doc $<
	sed -i 's/index.html/FAQ.html/g' doc/index.html
	mv doc/index.html $@

all_dest_gtk_javadoc_html_files = $(patsubst doc/api/%.html,%.html,$(shell find doc/api -name '*.html'))
dest_gtk_javadoc_dirs = $(patsubst doc/api/%,%,$(shell find doc/api -mindepth 1 -type d))

install-data-hook:
# install versionless jar symlink
	cd $(DESTDIR)$(gtk_jardir) && \
		mv -f gtk$(gtkapiversion).jar gtk$(gtkapiversion)-$(VERSION).jar && \
		$(LN_S) gtk$(gtkapiversion)-$(VERSION).jar gtk$(gtkapiversion).jar

# install api documentation
if BUILD_JAVADOC
	$(mkinstalldirs) $(DESTDIR)$(apidir)
	@for dir in $(dest_gtk_javadoc_dirs); \
	do \
	   $(mkinstalldirs) $(DESTDIR)$(apidir)/$${dir}; \
	done
	@for file in $(all_dest_gtk_javadoc_html_files); \
	do \
	   $(INSTALL_DATA) doc/api/$${file} $(DESTDIR)$(apidir)/$${file}; \
	done
endif

# install examples
	@for dir in $(examples); \
	do \
	   $(mkinstalldirs) $(DESTDIR)$(exampledir)/$${dir}; \
	done
	@for file in $(example_files); \
	do \
	   $(INSTALL_DATA) $(srcdir)/$${file} $(DESTDIR)$(exampledir)/`echo $${file} | \
	      sed 's%^doc/examples/%%'`; \
	done

uninstall-local:
	-rm -rf $(DESTDIR)$(datadir)/doc/libgtk-java-$(VERSION)
	-rm -f $(DESTDIR)$(gtk_jardir)/gtk$(gtkapiversion)-$(VERSION).jar

BUILT_SOURCES = \
	gtk2-java.pc \
	doc/examples/runExample.sh \
	src/java/org/gnu/glib/Config.java

EXTRA_DIST = \
	doc/FAQ.sgml \
	src/java/org/gnu/glib/Config.java.in \
	macros/jg_gtk_java.m4 \
	macros/jg_gnome_java.m4 \
	macros/jg_common.m4 \
	macros/jg_check_nativecompile.m4 \
	macros/am_path_gcj.m4 \
	macros/am_path_docbook.m4 \
	macros/ac_prog_javadoc.m4 \
	macros/ac_prog_javac_works.m4 \
	macros/ac_prog_javac.m4 \
	macros/ac_prog_jar.m4 \
	$(example_files)

# clean files and directories
CLEANFILES = \
	doc-stamp \
	doc/FAQ.html \
	src/java/org/gnu/glib/Config.class \
	$(all_gtk_jar_class_files) \
	$(shell find doc/api -name '*.html') \
	doc/api/package-list \
	doc/api/stylesheet.css \
	doc/api/resources/inherit.gif \
	gtk$(gtkapiversion).jar

clean-local:
	-rm -rf $(srcdir)/doc/FAQ $(srcdir)/doc/FAQ.junk
	-rm -rf doc/api

# distclean files and directories
DISTCLEANFILES = \
	$(srcdir)/aclocal.m4 \
	$(srcdir)/compile \
	$(srcdir)/config.guess \
	$(srcdir)/config.sub \
	$(srcdir)/depcomp \
	$(srcdir)/install-sh \
	$(srcdir)/ltmain.sh \
	$(srcdir)/missing

distclean-local:
	-rm -rf $(srcdir)/autom4te.cache
