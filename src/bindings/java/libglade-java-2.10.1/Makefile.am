AUTOMAKE_OPTIONS = subdir-objects

if BUILD_GCJ
lib_LTLIBRARIES = libgladejava.la libgladejni.la
else
lib_LTLIBRARIES = libgladejni.la
endif

if BUILD_GNOME_SUPPORT
java_glade_source_files = \
	src/java/org/gnu/glade/AdjustmentDelegate.java \
	src/java/org/gnu/glade/AppBarDelegate.java \
	src/java/org/gnu/glade/ButtonDelegate.java \
	src/java/org/gnu/glade/CalendarDelegate.java \
	src/java/org/gnu/glade/CellEditableDelegate.java \
	src/java/org/gnu/glade/CellRendererTextDelegate.java \
	src/java/org/gnu/glade/CheckMenuItemDelegate.java \
	src/java/org/gnu/glade/ClientDelegate.java \
	src/java/org/gnu/glade/ColorButtonDelegate.java \
	src/java/org/gnu/glade/ColorPickerDelegate.java \
	src/java/org/gnu/glade/ComboBoxDelegate.java \
	src/java/org/gnu/glade/ContainerDelegate.java \
	src/java/org/gnu/glade/DateEditDelegate.java \
	src/java/org/gnu/glade/DialogDelegate.java \
	src/java/org/gnu/glade/DruidPageDelegate.java \
	src/java/org/gnu/glade/EntryDelegate.java \
	src/java/org/gnu/glade/ExpanderDelegate.java \
	src/java/org/gnu/glade/ExposeDelegate.java \
	src/java/org/gnu/glade/FocusDelegate.java \
	src/java/org/gnu/glade/FontButtonDelegate.java \
	src/java/org/gnu/glade/FontPickerDelegate.java \
	src/java/org/gnu/glade/GenerateStubs.java \
	src/java/org/gnu/glade/GladeXMLException.java \
	src/java/org/gnu/glade/ItemDelegate.java \
	src/java/org/gnu/glade/KeyDelegate.java \
	src/java/org/gnu/glade/LibGlade.java \
	src/java/org/gnu/glade/LibGladeStubs.java \
	src/java/org/gnu/glade/LifeCycleDelegate.java \
	src/java/org/gnu/glade/ListenerDelegate.java \
	src/java/org/gnu/glade/MenuItemDelegate.java \
	src/java/org/gnu/glade/MouseDelegate.java \
	src/java/org/gnu/glade/MouseMotionDelegate.java \
	src/java/org/gnu/glade/NotebookDelegate.java \
	src/java/org/gnu/glade/OptionMenuDelegate.java \
	src/java/org/gnu/glade/RangeDelegate.java \
	src/java/org/gnu/glade/ScaleDelegate.java \
	src/java/org/gnu/glade/SpinDelegate.java \
	src/java/org/gnu/glade/TextBufferDelegate.java \
	src/java/org/gnu/glade/TextViewDelegate.java \
	src/java/org/gnu/glade/ToggleDelegate.java \
	src/java/org/gnu/glade/ToolBarDelegate.java \
	src/java/org/gnu/glade/ToolButtonDelegate.java \
	src/java/org/gnu/glade/TreeModelDelegate.java \
	src/java/org/gnu/glade/TreeSelectionDelegate.java \
	src/java/org/gnu/glade/TreeViewColumnDelegate.java \
	src/java/org/gnu/glade/TreeViewDelegate.java
else
java_glade_source_files = \
	src/java/org/gnu/glade/AdjustmentDelegate.java \
	src/java/org/gnu/glade/ButtonDelegate.java \
	src/java/org/gnu/glade/CalendarDelegate.java \
	src/java/org/gnu/glade/CellRendererTextDelegate.java \
	src/java/org/gnu/glade/CheckMenuItemDelegate.java \
	src/java/org/gnu/glade/ColorButtonDelegate.java \
	src/java/org/gnu/glade/ComboBoxDelegate.java \
	src/java/org/gnu/glade/ContainerDelegate.java \
	src/java/org/gnu/glade/DialogDelegate.java \
	src/java/org/gnu/glade/EntryDelegate.java \
	src/java/org/gnu/glade/ExpanderDelegate.java \
	src/java/org/gnu/glade/ExposeDelegate.java \
	src/java/org/gnu/glade/FocusDelegate.java \
	src/java/org/gnu/glade/FontButtonDelegate.java \
	src/java/org/gnu/glade/GenerateStubs.java \
	src/java/org/gnu/glade/GladeXMLException.java \
	src/java/org/gnu/glade/ItemDelegate.java \
	src/java/org/gnu/glade/KeyDelegate.java \
	src/java/org/gnu/glade/LibGlade.java \
	src/java/org/gnu/glade/LibGladeStubs.java \
	src/java/org/gnu/glade/LifeCycleDelegate.java \
	src/java/org/gnu/glade/ListenerDelegate.java \
	src/java/org/gnu/glade/MenuItemDelegate.java \
	src/java/org/gnu/glade/MouseDelegate.java \
	src/java/org/gnu/glade/MouseMotionDelegate.java \
	src/java/org/gnu/glade/NotebookDelegate.java \
	src/java/org/gnu/glade/OptionMenuDelegate.java \
	src/java/org/gnu/glade/RangeDelegate.java \
	src/java/org/gnu/glade/ScaleDelegate.java \
	src/java/org/gnu/glade/SpinDelegate.java \
	src/java/org/gnu/glade/TextBufferDelegate.java \
	src/java/org/gnu/glade/TextViewDelegate.java \
	src/java/org/gnu/glade/ToggleDelegate.java \
	src/java/org/gnu/glade/ToolBarDelegate.java \
	src/java/org/gnu/glade/ToolButtonDelegate.java \
	src/java/org/gnu/glade/TreeModelDelegate.java \
	src/java/org/gnu/glade/TreeSelectionDelegate.java \
	src/java/org/gnu/glade/TreeViewColumnDelegate.java \
	src/java/org/gnu/glade/TreeViewDelegate.java
endif

jni_glade_source_files = src/jni/org_gnu_glade_LibGlade.c

examples = \
	glade \
	glade-gnome \
	overholt

example_files = \
	doc/examples/glade/Example1.java \
	doc/examples/glade/LibGladeTest.java \
	doc/examples/glade/Test.java \
	doc/examples/glade/custom.glade \
	doc/examples/glade/example1.glade \
	doc/examples/glade/gtk.glade \
	doc/examples/glade/simple.glade \
	doc/examples/glade/test.glade  \
	doc/examples/gladegnome/LibGladeGnomeTest.java \
	doc/examples/gladegnome/gnome-druid.glade \
	doc/examples/gladegnome/gnome-propertybox.glade \
	doc/examples/gladegnome/gnome-widgets.glade \
	doc/examples/overholt/Simple.java \
	doc/examples/overholt/simple.glade

if BUILD_GCJ
libgladejava_la_SOURCES = $(java_glade_source_files)
if BUILD_GNOME_SUPPORT
libgladejava_la_GCJFLAGS = -fjni -I$(srcdir)/src/java -Isrc/java --classpath=$(GTKJAR):$(GNOMEJAR):$(srcdir)/src/java
libgladejava_la_LDFLAGS = $(GNOMEJAVA_LIBS) $(GTKJAVA_LIBS) -release $(apiversion)
else
libgladejava_la_GCJFLAGS = -fjni -I$(srcdir)/src/java -Isrc/java --classpath=$(GTKJAR):$(srcdir)/src/java
libgladejava_la_LDFLAGS = $(GTKJAVA_LIBS) -release $(apiversion)
endif
endif

libgladejni_la_SOURCES = $(jni_glade_source_files)
libgladejni_la_CFLAGS = $(LIBGLADE_CFLAGS) $(PLATFORM_CFLAGS) $(JNI_INCLUDES) $(GTKJAVA_CFLAGS)
libgladejni_la_LDFLAGS = $(LIBGLADE_LIBS) $(GTKJNI_LIBS) $(PLATFORM_LDFLAGS) -no-undefined -release $(apiversion)

# automake should support generating versioned jars
glade_jardir = $(jardir)
glade_jar_DATA = glade$(apiversion).jar

glade_jar_class_files = $(java_glade_source_files:.java=.class)

if BUILD_GNOME_SUPPORT
$(glade_jar_class_files): %.class: %.java
	$(JAVAC) -classpath "$(GTKJAR)$(PLATFORM_CLASSPATH_SEPARATOR)$(GNOMEJAR)$(PLATFORM_CLASSPATH_SEPARATOR)src/java$(PLATFORM_CLASSPATH_SEPARATOR)$(srcdir)/src/java" -d src/java $<
else
$(glade_jar_class_files): %.class: %.java
	$(JAVAC) -classpath "$(GTKJAR)$(PLATFORM_CLASSPATH_SEPARATOR)src/java$(PLATFORM_CLASSPATH_SEPARATOR)$(srcdir)/src/java" -d src/java $<
endif

# all_glade_jar_class_files includes inner-class generated .class files
# the sed command protects dollar signs in file names from shell expansion
all_glade_jar_class_files = $(shell find src/java -name '*.class' | sed 's%\$$%\\$$%g')

glade$(apiversion).jar: $(glade_jar_class_files)
	$(JAR) cf $@ $(patsubst src/java/%.class,-C src/java %.class,$(all_glade_jar_class_files))

# install pkg-config file
pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = glade-java.pc

# install examples script
exampledir = $(datadir)/doc/libglade-java-$(VERSION)/examples

# build api docs
apidir = $(datadir)/doc/libglade-java-$(VERSION)/api

if BUILD_JAVADOC
all-local: $(top_builddir)/doc-stamp
else
all-local:
endif

if BUILD_JAVADOC
doc-stamp: $(java_glade_source_files)
	$(JAVADOC) \
		-d doc/api \
		$(JAVADOC_OPTIONS) \
		-sourcepath $(srcdir)/src/java \
		-windowtitle "Java-Gnome $(VERSION) API Reference" \
		-doctitle "Java-Gnome $(VERSION) API Reference" \
		-footer "$(JAVADOC_FOOTER)" \
		-public \
		-classpath $(GTKJAR):$(GNOMEJAR):$(srcdir)/src/java:src/java \
		org.gnu.glade
	touch doc-stamp
endif

# install other docs
docdir = $(datadir)/doc/libglade-java-$(VERSION)
doc_DATA = $(srcdir)/AUTHORS $(srcdir)/COPYING \
	$(srcdir)/NEWS $(srcdir)/README 

all_dest_glade_javadoc_html_files = $(patsubst doc/api/%.html,%.html,$(shell find doc/api -name '*.html'))
dest_glade_javadoc_dirs = $(patsubst doc/api/%,%,$(shell find doc/api -mindepth 1 -type d))

install-data-hook:
	cd $(DESTDIR)$(datadir)/java && \
		mv -f glade$(apiversion).jar glade$(apiversion)-$(VERSION).jar && \
		$(LN_S) glade$(apiversion)-$(VERSION).jar glade$(apiversion).jar

# install api documentation
if BUILD_JAVADOC
	$(mkinstalldirs) $(DESTDIR)$(apidir)
	@for dir in $(dest_glade_javadoc_dirs); \
	do \
	   $(mkinstalldirs) $(DESTDIR)$(apidir)/$${dir}; \
	done
	@for file in $(all_dest_glade_javadoc_html_files); \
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
	-rm -rf $(DESTDIR)$(datadir)/doc/libglade-java-$(VERSION)
	-rm -f $(DESTDIR)$(glade_jardir)/glade$(apiversion)-$(VERSION).jar

BUILT_SOURCES = \
	glade-java.pc \
	src/java/org/gnu/glade/LibGlade.java

EXTRA_DIST = \
	src/java/org/gnu/glade/LibGlade.java.in \
	$(example_files) 

clean-local:
	-rm -rf doc/api

distclean-local:
	-rm -rf $(srcdir)/autom4te.cache

DISTCLEANFILES = \
	glade-java.pc \
	src/java/org/gnu/glade/LibGlade.java \
	$(srcdir)/aclocal.m4 \
	$(srcdir)/compile \
	$(srcdir)/config.guess \
	$(srcdir)/config.sub \
	$(srcdir)/depcomp \
	$(srcdir)/install-sh \
	$(srcdir)/ltmain.sh \
	$(srcdir)/missing

CLEANFILES = \
	doc-stamp \
	src/java/org/gnu/glade/LibGlade.class \
	$(all_glade_jar_class_files) \
	$(glade_javadoc_html_files) \
	$(shell find doc -name '*.html') \
	doc/api/package-list \
	doc/api/stylesheet.css \
	doc/api/resources/inherit.gif \
	glade$(apiversion).jar

