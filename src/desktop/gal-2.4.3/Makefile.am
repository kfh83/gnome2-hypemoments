SUBDIRS = po gal tests docs art

%-$(GAL_API_VERSION).pc: %.pc
	 cp $< $@

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = 		\
	gal-$(GAL_API_VERSION).pc

EXTRA_DIST = 							\
	$(pkgconfig_DATA:-$(GAL_API_VERSION).pc=.pc.in) 	\
	gal.spec.in						\
	MAINTAINERS						\
	AUTHORS							\
	iconv-detect.c						\
	intltool-extract.in					\
	intltool-merge.in					\
	intltool-update.in

DISTCLEANFILES = intltool-extract intltool-merge intltool-update iconv-detect.h $(pkgconfig_DATA)
