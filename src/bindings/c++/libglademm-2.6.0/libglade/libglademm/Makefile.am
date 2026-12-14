## Copyright (c) 2001
## The libglademm development team.

SUBDIRS			= private

sublib_name		= libglademm
sublib_libname = libglademm-2.4
sublib_libversion = $(LIBGLADEMM_SO_VERSION)
sublib_namespace	= Glade
sublib_cflags		= $(LIBGLADEMM_CFLAGS)
sublib_topdir = libglade

files_extra_h		=  init.h variablesmap.h
files_extra_cc		=  init.cc variablesmap.cc

include $(top_srcdir)/build_shared/Makefile_build_gensrc.am_fragment

lib_LTLIBRARIES			= libglademm-2.4.la
libglademm_2_4_la_SOURCES	= $(files_all_cc)
libglademm_2_4_la_LDFLAGS	= $(common_ldflags)
libglademm_2_4_la_LIBADD	= $(LIBGLADEMM_LIBS)

