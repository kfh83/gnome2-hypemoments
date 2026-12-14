AUTOMAKE_OPTIONS = subdir-objects

if BUILD_GCJ
lib_LTLIBRARIES = libgnomejava.la libgnomejni.la
else
lib_LTLIBRARIES = libgnomejni.la
endif

java_gnome_source_files = \
	src/java/org/gnu/gnome/About.java \
	src/java/org/gnu/gnome/App.java \
	src/java/org/gnu/gnome/AppBar.java \
	src/java/org/gnu/gnome/Canvas.java \
	src/java/org/gnu/gnome/CanvasBpath.java \
	src/java/org/gnu/gnome/CanvasClipgroup.java \
	src/java/org/gnu/gnome/CanvasEllipse.java \
	src/java/org/gnu/gnome/CanvasGroup.java \
	src/java/org/gnu/gnome/CanvasItem.java \
	src/java/org/gnu/gnome/CanvasLine.java \
	src/java/org/gnu/gnome/CanvasPathDef.java \
	src/java/org/gnu/gnome/CanvasPixbuf.java \
	src/java/org/gnu/gnome/CanvasPoints.java \
	src/java/org/gnu/gnome/CanvasPolygon.java \
	src/java/org/gnu/gnome/CanvasRE.java \
	src/java/org/gnu/gnome/CanvasRect.java \
	src/java/org/gnu/gnome/CanvasRichText.java \
	src/java/org/gnu/gnome/CanvasShape.java \
	src/java/org/gnu/gnome/CanvasText.java \
	src/java/org/gnu/gnome/CanvasWidget.java \
	src/java/org/gnu/gnome/Client.java \
	src/java/org/gnu/gnome/ClientFlags.java \
	src/java/org/gnu/gnome/UIInfoType.java \
	src/java/org/gnu/gnome/ColorPicker.java \
	src/java/org/gnu/gnome/Config.java \
	src/java/org/gnu/gnome/DateEdit.java \
	src/java/org/gnu/gnome/DateEditFlags.java \
	src/java/org/gnu/gnome/ClientState.java \
	src/java/org/gnu/gnome/Druid.java \
	src/java/org/gnu/gnome/DruidPage.java \
	src/java/org/gnu/gnome/DruidPageEdge.java \
	src/java/org/gnu/gnome/DruidPageStandard.java \
	src/java/org/gnu/gnome/EdgePosition.java \
	src/java/org/gnu/gnome/Entry.java \
	src/java/org/gnu/gnome/FileDomain.java \
	src/java/org/gnu/gnome/FileEntry.java \
	src/java/org/gnu/gnome/FontPicker.java \
	src/java/org/gnu/gnome/FontPickerMode.java \
	src/java/org/gnu/gnome/GConf.java \
	src/java/org/gnu/gnome/Gnome.java \
	src/java/org/gnu/gnome/GnomeStockItem.java \
	src/java/org/gnu/gnome/HRef.java \
	src/java/org/gnu/gnome/Help.java \
	src/java/org/gnu/gnome/HelpError.java \
	src/java/org/gnu/gnome/HelpException.java \
	src/java/org/gnu/gnome/IconEntry.java \
	src/java/org/gnu/gnome/IconList.java \
	src/java/org/gnu/gnome/IconListMode.java \
	src/java/org/gnu/gnome/IconSelection.java \
	src/java/org/gnu/gnome/IconTextItem.java \
	src/java/org/gnu/gnome/UIPixmapType.java \
	src/java/org/gnu/gnome/ModuleInfo.java \
	src/java/org/gnu/gnome/PasswordDialog.java \
	src/java/org/gnu/gnome/PixmapEntry.java \
	src/java/org/gnu/gnome/PopupMenu.java \
	src/java/org/gnu/gnome/PreferencesType.java \
	src/java/org/gnu/gnome/Program.java \
	src/java/org/gnu/gnome/RestartStyle.java \
	src/java/org/gnu/gnome/SaveStyle.java \
	src/java/org/gnu/gnome/Scores.java \
	src/java/org/gnu/gnome/Sound.java \
	src/java/org/gnu/gnome/UIBuilderData.java \
	src/java/org/gnu/gnome/UIInfo.java \
	src/java/org/gnu/gnome/InteractStyle.java \
	src/java/org/gnu/gnome/UIInfoConfigurableTypes.java \
	src/java/org/gnu/gnome/DialogType.java \
	src/java/org/gnu/gnome/Url.java \
	src/java/org/gnu/gnome/Util.java \
	src/java/org/gnu/gnome/WindowIcon.java \
	src/java/org/gnu/gnome/event/AppBarEvent.java \
	src/java/org/gnu/gnome/event/AppBarListener.java \
	src/java/org/gnu/gnome/event/ClientEvent.java \
	src/java/org/gnu/gnome/event/ClientListener.java \
	src/java/org/gnu/gnome/event/ColorPickerEvent.java \
	src/java/org/gnu/gnome/event/ColorPickerListener.java \
	src/java/org/gnu/gnome/event/DateEditEvent.java \
	src/java/org/gnu/gnome/event/DateEditListener.java \
	src/java/org/gnu/gnome/event/DruidPageChangeEvent.java \
	src/java/org/gnu/gnome/event/DruidPageChangeListener.java \
	src/java/org/gnu/gnome/event/DruidPageSetupEvent.java \
	src/java/org/gnu/gnome/event/DruidPageSetupListener.java \
	src/java/org/gnu/gnome/event/FontPickerEvent.java \
	src/java/org/gnu/gnome/event/FontPickerListener.java \
	src/java/org/gnu/gnome/event/IconEntryEvent.java \
	src/java/org/gnu/gnome/event/IconEntryListener.java 

jni_gnome_source_files = \
	src/jni/org_gnu_gnome_About.c \
	src/jni/org_gnu_gnome_App.c \
	src/jni/org_gnu_gnome_AppBar.c \
	src/jni/org_gnu_gnome_Canvas.c \
	src/jni/org_gnu_gnome_CanvasBpath.c \
	src/jni/org_gnu_gnome_CanvasClipgroup.c \
	src/jni/org_gnu_gnome_CanvasEllipse.c \
	src/jni/org_gnu_gnome_CanvasGroup.c \
	src/jni/org_gnu_gnome_CanvasItem.c \
	src/jni/org_gnu_gnome_CanvasLine.c \
	src/jni/org_gnu_gnome_CanvasPathDef.c \
	src/jni/org_gnu_gnome_CanvasPixbuf.c \
	src/jni/org_gnu_gnome_CanvasPoints.c \
	src/jni/org_gnu_gnome_CanvasPolygon.c \
	src/jni/org_gnu_gnome_CanvasRE.c \
	src/jni/org_gnu_gnome_CanvasRect.c \
	src/jni/org_gnu_gnome_CanvasRichText.c \
	src/jni/org_gnu_gnome_CanvasShape.c \
	src/jni/org_gnu_gnome_CanvasText.c \
	src/jni/org_gnu_gnome_CanvasWidget.c \
	src/jni/org_gnu_gnome_Client.c \
	src/jni/org_gnu_gnome_ColorPicker.c \
	src/jni/org_gnu_gnome_Config.c \
	src/jni/org_gnu_gnome_DateEdit.c \
	src/jni/org_gnu_gnome_Druid.c \
	src/jni/org_gnu_gnome_DruidPage.c \
	src/jni/org_gnu_gnome_DruidPageEdge.c \
	src/jni/org_gnu_gnome_DruidPageStandard.c \
	src/jni/org_gnu_gnome_Entry.c \
	src/jni/org_gnu_gnome_FileEntry.c \
	src/jni/org_gnu_gnome_FontPicker.c \
	src/jni/org_gnu_gnome_GConf.c \
	src/jni/org_gnu_gnome_Gnome.c \
	src/jni/org_gnu_gnome_HRef.c \
	src/jni/org_gnu_gnome_Help.c \
	src/jni/org_gnu_gnome_IconEntry.c \
	src/jni/org_gnu_gnome_IconList.c \
	src/jni/org_gnu_gnome_IconSelection.c \
	src/jni/org_gnu_gnome_IconTextItem.c \
	src/jni/org_gnu_gnome_ModuleInfo.c \
	src/jni/org_gnu_gnome_PasswordDialog.c \
	src/jni/org_gnu_gnome_PixmapEntry.c \
	src/jni/org_gnu_gnome_PopupMenu.c \
	src/jni/org_gnu_gnome_Program.c \
	src/jni/org_gnu_gnome_Scores.c \
	src/jni/org_gnu_gnome_Sound.c \
	src/jni/org_gnu_gnome_UIBuilderData.c \
	src/jni/org_gnu_gnome_UIInfo.c \
	src/jni/org_gnu_gnome_Url.c \
	src/jni/org_gnu_gnome_Util.c \
	src/jni/org_gnu_gnome_WindowIcon.c

examples = \
	app \
	appbar \
	canvas \
	colorpicker \
	dateedit \
	druid \
	entry \
	fileentry \
	fontpick \
	gnomeconfig \
	gnomesound \
	gnomeurl \
	href \
	iconentry \
	popupmenu \
	radiomenu \
	radiotoolbar \
	simplemenu \
	stockmenu \
	stocktoolbar \
	testgnome
	
example_files = \
	doc/examples/runExample.sh.in \
	doc/examples/app/AppExample.java \
	doc/examples/appbar/Appbar.java \
	doc/examples/canvas/CanvasExample.java \
	doc/examples/colorpicker/ColorPickerTest.java \
	doc/examples/dateedit/DateEditExample.java \
	doc/examples/druid/DruidExample.java \
	doc/examples/entry/EntryTest.java \
	doc/examples/fileentry/FileEntryTest.java \
	doc/examples/fontpick/FontPick.java \
	doc/examples/gnomeconfig/ReadConfig.java \
	doc/examples/gnomeconfig/WriteConfig.java \
	doc/examples/gnomesound/SoundTest.java \
	doc/examples/gnomesound/startup.wav \
	doc/examples/gnomeurl/UrlTest.java \
	doc/examples/href/HrefExample.java \
	doc/examples/iconentry/IconEntryExample.java \
	doc/examples/popupmenu/PopupMenuExample.java \
	doc/examples/radiomenu/RadioMenu.java \
	doc/examples/radiotoolbar/RadioToolbar.java \
	doc/examples/simplemenu/SimpleMenu.java \
	doc/examples/stockmenu/StockMenu.java \
	doc/examples/stockmenu/topic.dat \
	doc/examples/stocktoolbar/StockToolbar.java \
	doc/examples/testgnome/TestGNOME.java
	
tutorial_files = \
	doc/tutorial/First.java \
	doc/tutorial/Second.java \
	doc/tutorial/Third.java \
	doc/tutorial/Fourth.java

if BUILD_GCJ
libgnomejava_la_SOURCES = $(java_gnome_source_files)
libgnomejava_la_GCJFLAGS = -fjni -I$(srcdir)/src/java -Isrc/java --classpath=$(GTKJAR):$(srcdir)/src/java
libgnomejava_la_LDFLAGS = $(GTKJAVA_LIBS) -release $(apiversion)
endif

libgnomejni_la_SOURCES = $(jni_gnome_source_files)
libgnomejni_la_CFLAGS = $(GNOME_CFLAGS) $(JNI_INCLUDES) $(GTKJAVA_CFLAGS) -I$(includedir)
libgnomejni_la_LDFLAGS = $(GNOME_LIBS) $(GTKJNI_LIBS) -release $(apiversion)

# automake should support generating versioned jars
gnome_jardir = $(jardir)
gnome_jar_DATA = gnome$(apiversion).jar

gnome_jar_class_files = $(java_gnome_source_files:.java=.class)

$(gnome_jar_class_files): %.class: %.java
	$(JAVAC) -classpath $(GTKJAR):$(srcdir)/src/java:src/java -d src/java $<

# all_gnome_jar_class_files includes inner-class generated .class files
# the sed command protects dollar signs in file names from shell expansion
all_gnome_jar_class_files = $(shell find src/java -name '*.class' | sed 's%\$$%\\$$%g')

gnome$(apiversion).jar: $(gnome_jar_class_files)
	$(JAR) cf $@ $(patsubst src/java/%.class,-C src/java %.class,$(all_gnome_jar_class_files))

# install pkg-config file
pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = gnome2-java.pc

# install examples script
exampledir = $(datadir)/doc/libgnome-java-$(VERSION)/examples
example_SCRIPTS = doc/examples/runExample.sh
example_DATA = doc/examples/runExample.sh

#install tutorial
tutorialdir = $(datadir)/doc/libgnome-java-$(VERSION)/tutorial
if HAVE_DOCBOOK
tutorial_DATA = doc/doc/GNOME-tutorial.sgml doc/doc/index.html $(shell find doc/doc -name '*.html')
else
tutorial_DATA = doc/doc/GNOME-tutorial.sgml
endif

# build api docs
apidir = $(datadir)/doc/libgnome-java-$(VERSION)/api

if BUILD_JAVADOC
all-local: $(top_builddir)/doc-stamp
else
all-local:
endif

if BUILD_JAVADOC
doc-stamp: $(java_gnome_source_files)
	$(JAVADOC) \
		-d doc/api \
		$(JAVADOC_OPTIONS) \
		-sourcepath $(srcdir)/src/java \
		-windowtitle "Java-Gnome $(VERSION) API Reference" \
		-doctitle "Java-Gnome $(VERSION) API Reference" \
		-footer "$(JAVADOC_FOOTER)" \
		-public \
		-classpath $(GTKJAR):$(srcdir)/src/java:src/java \
		org.gnu.gnome \
		org.gnu.gnome.event
	touch doc-stamp
endif

# install other docs
docdir = $(datadir)/doc/libgnome-java-$(VERSION)
doc_DATA = $(srcdir)/AUTHORS $(srcdir)/COPYING \
	$(srcdir)/NEWS $(srcdir)/README 

# build tutorial
doc/doc/index.html: doc/doc/GNOME-tutorial.sgml
	$(DOCBOOK) -o doc/doc $<

all_dest_gnome_javadoc_html_files = $(patsubst doc/api/%.html,%.html,$(shell find doc/api -name '*.html'))
dest_gnome_javadoc_dirs = $(patsubst doc/api/%,%,$(shell find doc/api -mindepth 1 -type d))

install-data-hook:
	cd $(DESTDIR)$(datadir)/java && \
		mv -f gnome$(apiversion).jar gnome$(apiversion)-$(VERSION).jar && \
		$(LN_S) gnome$(apiversion)-$(VERSION).jar gnome$(apiversion).jar

# install api documentation
if BUILD_JAVADOC
	$(mkinstalldirs) $(DESTDIR)$(apidir)
	@for dir in $(dest_gnome_javadoc_dirs); \
	do \
	   $(mkinstalldirs) $(DESTDIR)$(apidir)/$${dir}; \
	done
	@for file in $(all_dest_gnome_javadoc_html_files); \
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
	
# install tutorial files
	$(mkinstalldirs) $(DESTDIR)$(tutorialdir)/examples
	@for file in $(tutorial_files); \
	do \
		$(INSTALL_DATA) $(srcdir)/$${file} $(DESTDIR)$(tutorialdir)/examples/`echo $${file} | \
			sed 's%^doc/tutorial/%%'`; \
	done

uninstall-local:
	-rm -rf $(DESTDIR)$(datadir)/doc/libgnome-java-$(VERSION)
	-rm -f $(DESTDIR)$(gnome_jardir)/gnome$(apiversion)-$(VERSION).jar

BUILT_SOURCES = \
	gnome2-java.pc \
	doc/examples/runExample.sh \
	src/java/org/gnu/gnome/Gnome.java \
	src/java/org/gnu/gnome/Program.java

EXTRA_DIST = \
	src/java/org/gnu/gnome/Gnome.java.in \
	src/java/org/gnu/gnome/Program.java.in \
	$(example_files) \
	doc/doc/GNOME-tutorial.sgml \
	doc/tutorial/First.java \
	doc/tutorial/Second.java \
	doc/tutorial/Third.java \
	doc/tutorial/Fourth.java

CLEANFILES = \
	doc-stamp \
	src/java/org/gnu/gnome/Gnome.java \
	src/java/org/gnu/gnome/Program.java \
	$(all_gnome_jar_class_files) \
	$(gnome_javadoc_html_files) \
	$(shell find doc -name '*.html') \
	doc/api/package-list \
	doc/api/stylesheet.css \
	doc/api/resources/inherit.gif \
	gnome$(apiversion).jar

clean-local:
	-rm -rf $(srcdir)/doc/GNOME-tutorial $(srcdir)/doc/GNOME-tutorial.junk
	-rm -rf doc/api

distclean-local:
	-rm -rf $(srcdir)/autom4te.cache

DISTCLEANFILES = \
	$(srcdir)/aclocal.m4 \
	$(srcdir)/compile \
	$(srcdir)/config.guess \
	$(srcdir)/config.sub \
	$(srcdir)/depcomp \
	$(srcdir)/install-sh \
	$(srcdir)/ltmain.sh \
	$(srcdir)/missing
