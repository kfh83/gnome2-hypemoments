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

AC_INIT(src/jni/org_gnu_gnome_App.c)
AC_CONFIG_AUX_DIR(.)
AM_INIT_AUTOMAKE(libgnome-java, 2.10.1)

AM_PROG_GCJ

AC_DISABLE_STATIC
AC_PROG_LIBTOOL

apiversion="2.10"
VERSION="2.10.1"

INSTALLED_CLASSPATH=\${prefix}/share/java/gnome${apiversion}-${VERSION}.jar 
INSTALLED_JNI_DIR=\${prefix}/lib/
AC_SUBST(INSTALLED_CLASSPATH)
AC_SUBST(INSTALLED_JNI_DIR)

AC_SUBST(apiversion)

BUILDDIR=`pwd`

INSTALLED_CLASSPATH_BUILDPLACE=$BUILDDIR/lib/gnome${apiversion}-${VERSION}.jar 
INSTALLED_JNI_DIR_BUILDPLACE=$BUILDDIR/lib/
AC_SUBST(INSTALLED_CLASSPATH_BUILDPLACE)
AC_SUBST(INSTALLED_JNI_DIR_BUILDPLACE)

JG_GTK_JAVA(2.6)

JG_COMMON
AM_PROG_CC_C_O

PKG_CHECK_MODULES(GNOME, libgnomeui-2.0 >= 2.10.0 libgnomecanvas-2.0 >= 2.10.0)
AC_SUBST(GNOME_CFLAGS)
AC_SUBST(GNOME_LIBS)

AC_CONFIG_FILES([Makefile])
AC_CONFIG_FILES([gnome2-java.pc])
AC_CONFIG_FILES([doc/examples/runExample.sh], [chmod +x doc/examples/runExample.sh])
AC_CONFIG_FILES([src/java/org/gnu/gnome/Gnome.java])
AC_CONFIG_FILES([src/java/org/gnu/gnome/Program.java])
AC_OUTPUT

