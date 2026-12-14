AUTOMAKE_OPTIONS = subdir-objects

if BUILD_GCJ
lib_LTLIBRARIES = libgconfjava.la libgconfjni.la
else
lib_LTLIBRARIES = libgconfjni.la
endif

java_gconf_source_files = \
	src/java/org/gnu/gconf/ConfClient.java \
	src/java/org/gnu/gconf/ConfClientListener.java \
	src/java/org/gnu/gconf/ConfClientPreloadType.java \
	src/java/org/gnu/gconf/ConfEntry.java \
	src/java/org/gnu/gconf/ConfException.java \
	src/java/org/gnu/gconf/ConfMetaInfo.java \
	src/java/org/gnu/gconf/ConfSchema.java \
	src/java/org/gnu/gconf/ConfValue.java \
	src/java/org/gnu/gconf/ConfValueType.java 

jni_gconf_source_files = \
	src/jni/org_gnu_gconf_ConfClient.c \
	src/jni/org_gnu_gconf_ConfEntry.c \
	src/jni/org_gnu_gconf_ConfMetaInfo.c \
	src/jni/org_gnu_gconf_ConfSchema.c \
	src/jni/org_gnu_gconf_ConfValue.c

examples = gconf

example_files = \
	doc/examples/gconf/BasicGConfApp.java \
	doc/examples/runExample.sh


if BUILD_GCJ
libgconfjava_la_SOURCES = $(java_gconf_source_files)
libgconfjava_la_GCJFLAGS = -fjni -I$(srcdir)/src/java -Isrc/java --classpath=$(GTKJAR):$(srcdir)/src/java
libgconfjava_la_LDFLAGS = $(GTKJAVA_LIBS) -release $(apiversion)
endif

libgconfjni_la_SOURCES = $(jni_gconf_source_files)
libgconfjni_la_CFLAGS = $(GCONF_CFLAGS) $(JNI_INCLUDES) $(GTKJAVA_CFLAGS) -I$(includedir)
libgconfjni_la_LDFLAGS = $(GCONF_LIBS) $(GTKJNI_LIBS) -release $(apiversion)

# automake should support generating versioned jars
gconf_jardir = $(jardir)
gconf_jar_DATA = gconf$(apiversion).jar

gconf_jar_class_files = $(java_gconf_source_files:.java=.class)

$(gconf_jar_class_files): %.class: %.java
	$(JAVAC) -classpath $(GTKJAR):$(srcdir)/src/java:src/java -d src/java $<

# all_gconf_jar_class_files includes inner-class generated .class files
# the sed command protects dollar signs in file names from shell expansion
all_gconf_jar_class_files = $(shell find src/java -name '*.class' | sed 's%\$$%\\$$%g')

gconf$(apiversion).jar: $(gconf_jar_class_files)
	$(JAR) cf $@ $(patsubst src/java/%.class,-C src/java %.class,$(all_gconf_jar_class_files))

# install pkg-config file
pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = gconf-java.pc

# install examples script
exampledir = $(datadir)/doc/libgconf-java-$(VERSION)/examples

# build api docs
apidir = $(datadir)/doc/libgconf-java-$(VERSION)/api

if BUILD_JAVADOC
all-local: $(top_builddir)/doc-stamp
else
all-local:
endif

if BUILD_JAVADOC
doc-stamp: $(java_gconf_source_files)
	$(JAVADOC) \
		-d doc/api \
		$(JAVADOC_OPTIONS) \
		-sourcepath $(srcdir)/src/java \
		-windowtitle "Java-Gnome $(VERSION) API Reference" \
		-doctitle "Java-Gnome $(VERSION) API Reference" \
		-footer "$(JAVADOC_FOOTER)" \
		-public \
		-classpath $(GTKJAR):$(srcdir)/src/java:src/java \
		org.gnu.gconf
	touch doc-stamp
endif

# install other docs
docdir = $(datadir)/doc/libgconf-java-$(VERSION)
doc_DATA = $(srcdir)/AUTHORS $(srcdir)/COPYING \
	$(srcdir)/NEWS $(srcdir)/README 

all_dest_gconf_javadoc_html_files = $(patsubst doc/api/%.html,%.html,$(shell find doc/api -name '*.html'))
dest_gconf_javadoc_dirs = $(patsubst doc/api/%,%,$(shell find doc/api -mindepth 1 -type d))

install-data-hook:
	cd $(DESTDIR)$(datadir)/java && \
		mv -f gconf$(apiversion).jar gconf$(apiversion)-$(VERSION).jar && \
		$(LN_S) gconf$(apiversion)-$(VERSION).jar gconf$(apiversion).jar

# install api documentation
if BUILD_JAVADOC
	$(mkinstalldirs) $(DESTDIR)$(apidir)
	@for dir in $(dest_gconf_javadoc_dirs); \
	do \
	   $(mkinstalldirs) $(DESTDIR)$(apidir)/$${dir}; \
	done
	@for file in $(all_dest_gconf_javadoc_html_files); \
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
	-rm -rf $(DESTDIR)$(datadir)/doc/libgconf-java-$(VERSION)
	-rm -f $(DESTDIR)$(gconf_jardir)/gconf$(apiversion)-$(VERSION).jar

BUILT_SOURCES = \
	gconf-java.pc \
	src/java/org/gnu/gconf/ConfClient.java

EXTRA_DIST = \
	src/java/org/gnu/gconf/ConfClient.java.in \
	$(example_files) 

clean-local:
	-rm -rf doc/api

distclean-local:
	-rm -rf $(srcdir)/autom4te.cache

DISTCLEANFILES = \
	gconf-java.pc \
	doc/examples/runExample.sh \
	src/java/org/gnu/gconf/ConfClient.java \
	$(srcdir)/Makefile.in \
	$(srcdir)/aclocal.m4 \
	$(srcdir)/compile \
	$(srcdir)/config.guess \
	$(srcdir)/config.sub \
	$(srcdir)/configure \
	$(srcdir)/depcomp \
	$(srcdir)/install-sh \
	$(srcdir)/ltmain.sh \
	$(srcdir)/missing

CLEANFILES = \
	doc-stamp \
	src/java/org/gnu/gconf/ConfClient.class \
	$(all_gconf_jar_class_files) \
	$(gconf_javadoc_html_files) \
	$(shell find doc -name '*.html') \
	doc/api/package-list \
	doc/api/stylesheet.css \
	doc/api/resources/inherit.gif \
	gconf$(apiversion).jar

