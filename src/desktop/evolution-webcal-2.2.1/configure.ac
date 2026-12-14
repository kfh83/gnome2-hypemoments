dnl Process this file with autoconf to produce a configure script.
AC_PREREQ(2.53)

AC_INIT(evolution-webcal, 2.2.1)
AC_CONFIG_SRCDIR(config.h.in)
AC_COPYRIGHT([Copyright 2004-2005 Novell, Inc.])

AM_INIT_AUTOMAKE(AC_PACKAGE_NAME, AC_PACKAGE_VERSION)
AM_CONFIG_HEADER(config.h)

AC_ISC_POSIX
AC_PROG_CC
AC_PROG_INTLTOOL

GETTEXT_PACKAGE=$PACKAGE
dnl Add the languages which your application supports here.
AC_DEFINE_UNQUOTED(GETTEXT_PACKAGE, "$PACKAGE",
	[translation domain of this package])
AC_SUBST(GETTEXT_PACKAGE)

ALL_LINGUAS="ar az bg bn bs ca cs cy da de el en_CA en_GB es et eu fa fi fr gu hi hu id it ja ko lt mk ms nb ne nl no or pa pl pt pt_BR ru rw sq sr sr@Latn sv ta th tr uk vi xh zh_CN zh_TW"
AM_GLIB_GNU_GETTEXT

# AM_GLIB_GNU_GETTEXT above subst. $DATADIRNAME
# this is the directory where the *.{mo,gmo} files are installed
localedir='${prefix}/${DATADIRNAME}/locale'
AC_SUBST(localedir)

AC_PATH_PROG(GCONFTOOL, gconftool-2, no)
AM_GCONF_SOURCE_2

PKG_CHECK_MODULES(EVOLUTION_WEBCAL, gtk+-2.0 >= 2.4 libgnomeui-2.0 libecal-1.2 >= 1.1.0 libsoup-2.2 >= 2.1.8)
AC_SUBST(EVOLUTION_WEBCAL_CFLAGS)
AC_SUBST(EVOLUTION_WEBCAL_LIBS)

AC_CONFIG_FILES([
Makefile
po/Makefile.in
src/Makefile
])

AC_OUTPUT

