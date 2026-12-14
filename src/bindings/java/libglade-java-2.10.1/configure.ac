dnl Process this file with autoconf to produce a configure script.
dnl
dnl This file is part of Java-GNOME.
dnl
dnl Java-GNOME is free software; you can redistribute it and/or modify it
dnl under the terms of the GNU General Public License as published by
dnl the Free Software Foundation; either version 2, or (at your option)
dnl any later version.
dnl
dnl Java-GNOME is distributed in the hope that it will be useful, but
dnl WITHOUT ANY WARRANTY; without even the implied warranty of
dnl MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
dnl GNU General Public License for more details.
dnl
dnl You should have received a copy of the GNU General Public License
dnl along with Jade; see the file COPYING.  If not, write to
dnl the Free Software Foundation, 675 Mass Ave, Cambridge, MA 02139, USA.

AC_INIT(src/jni/org_gnu_glade_LibGlade.c)
AC_CONFIG_AUX_DIR(.)
AM_INIT_AUTOMAKE(libglade-java, 2.10.1)

AM_PROG_GCJ

AC_DISABLE_STATIC
AC_LIBTOOL_WIN32_DLL
AC_PROG_LIBTOOL

apiversion="2.10"
VERSION="2.10.1"
WINDOWS_LIB_VERSION="2-10"

INSTALLED_CLASSPATH=\${prefix}/share/java/glade${apiversion}-${VERSION}.jar 
INSTALLED_JNI_DIR=\${prefix}/lib/
AC_SUBST(INSTALLED_CLASSPATH)
AC_SUBST(INSTALLED_JNI_DIR)

AC_SUBST(apiversion)

BUILDDIR=`pwd`

INSTALLED_CLASSPATH_BUILDPLACE=$BUILDDIR/lib/glade${apiversion}-${VERSION}.jar 
INSTALLED_JNI_DIR_BUILDPLACE=$BUILDDIR/lib/
AC_SUBST(INSTALLED_CLASSPATH_BUILDPLACE)
AC_SUBST(INSTALLED_JNI_DIR_BUILDPLACE)

AC_ARG_WITH(gnome,[  --without-gnome    Do not build support for GNOME widgets],
        gnome="no", gnome="yes")
AM_CONDITIONAL(BUILD_GNOME_SUPPORT, test $gnome = "yes")


JG_GTK_JAVA(2.6)
if test $gnome = "yes"; then
	JG_GNOME_JAVA(2.10)
fi

JG_COMMON

if test $platform_win32 = "yes"; then
	PLATFORM_VERSION=${WINDOWS_LIB_VERSION}
	PLATFORM_LIBRARY="libgladejni-"
else
	PLATFORM_VERSION=${apiversion}
	PLATFORM_LIBRARY="gladejni-"
fi

AC_SUBST(PLATFORM_VERSION)
AC_SUBST(PLATFORM_LIBRARY)

AM_PROG_CC_C_O

if test $gnome = "yes"; then
	PKG_CHECK_MODULES(GNOME, libgnomeui-2.0 >= 2.9.2 libgnomecanvas-2.0 >= 2.9.2)
	AC_SUBST(GNOME_CFLAGS)
	AC_SUBST(GNOME_LIBS)
fi

PKG_CHECK_MODULES(LIBGLADE, libglade-2.0 >= 2.5.0)
AC_SUBST(LIBGLADE_CFLAGS)
AC_SUBST(LIBGLADE_LIBS)

AC_CONFIG_FILES([Makefile])
AC_CONFIG_FILES([glade-java.pc])
AC_CONFIG_FILES([doc/examples/runExample.sh], [chmod +x doc/examples/runExample.sh])
AC_CONFIG_FILES([src/java/org/gnu/glade/LibGlade.java])
AC_OUTPUT

