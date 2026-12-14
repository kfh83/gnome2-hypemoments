SUBDIRS = po idl src bonobo pixmaps help omf-install

DESKTOP_IN_FILES=ggv.desktop.in
DESKTOP_FILES=$(DESKTOP_IN_FILES:.desktop.in=.desktop)

schemasdir = $(GCONF_SCHEMA_FILE_DIR)
schemas_in_files = ggv.schemas.in
schemas_DATA = $(schemas_in_files:.schemas.in=.schemas)

@INTLTOOL_SCHEMAS_RULE@

EXTRA_DIST = 			\
	$(DESKTOP_FILES)	\
	$(DESKTOP_IN_FILES)	\
	ggv.spec.in 		\
	ggv.spec		\
	$(schemas_DATA)		\
	$(schemas_in_files)	\
	xmldocs.make		\
        intltool-extract.in     \
	intltool-update.in      \
        intltool-merge.in       \
	COPYING-DOCS		\
	TODO			\
	MAINTAINERS

Graphicsdir = $(datadir)/applications
Graphics_DATA = $(DESKTOP_FILES)

@INTLTOOL_DESKTOP_RULE@

if GCONF_SCHEMAS_INSTALL
install-data-local:
	if test -z "$(DESTDIR)" ; then \
		for p in $(schemas_DATA) ; do \
			GCONF_CONFIG_SOURCE=$(GCONF_SCHEMA_CONFIG_SOURCE) $(GCONFTOOL) --makefile-install-rule $(top_srcdir)/$$p ; \
		done ; \
	fi
else
install-data-local:
endif
