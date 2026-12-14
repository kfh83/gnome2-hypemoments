
SUBDIRS = po src

DISTCHECK_CONFIGURE_FLAGS = --disable-schemas-install

schemasdir = $(GCONF_SCHEMA_FILE_DIR)
schemas_in_files = evolution-webcal.schemas.in.in
schemas_DATA = $(schemas_in_files:.schemas.in.in=.schemas)
%.schemas.in: %.schemas.in.in
	sed -e "s#\@libexecdir\@#@libexecdir@#g" $< > $@

@INTLTOOL_SCHEMAS_RULE@

if GCONF_SCHEMAS_INSTALL
install-schemas: $(schemas_DATA)
	if [ -z "$(DESTDIR)" ]; then \
		GCONF_CONFIG_SOURCE="$(GCONF_SCHEMA_CONFIG_SOURCE)" \
		$(GCONFTOOL) --makefile-install-rule \
		$(top_builddir)/$(schemas_DATA); \
	fi
else
install-schemas:
endif

install-data-local: install-schemas

EXTRA_DIST = \
	TODO \
	$(schemas_in_files) \
	intltool-extract.in \
	intltool-merge.in \
	intltool-update.in

DISTCLEANFILES = \
	intltool-extract \
	intltool-merge \
	intltool-update

CLEANFILES = \
	$(schemas_DATA)

MAINTAINERCLEANFILES = \
  Makefile.in \
  aclocal.m4 \
  config.guess \
  config.h.in \
  config.sub \
  configure \
  depcomp \
  install-sh \
  intltool-extract.in \
  intltool-merge.in \
  intltool-update.in \
  libtool \
  ltmain.sh \
  missing \
	mkinstalldirs \
  po/Makefile.in.in \
  po/$(GETTEXT_PACKAGE).pot

