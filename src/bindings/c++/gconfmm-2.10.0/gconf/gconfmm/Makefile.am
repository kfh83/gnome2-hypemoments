## Copyright (c) 2002
## The gconfmm development team.

SUBDIRS			= private

sublib_name		= gconfmm
sublib_libname = gconfmm-2.6
sublib_libversion = $(GCONFMM_SO_VERSION)
sublib_namespace	= Conf
sublib_cflags		= $(GCONFMM_CFLAGS)
sublib_topdir = gconf

files_extra_h	= callback.h init.h value_listhelpers.h setinterface.h
files_extra_h_private = 
files_extra_cc	= callback.cc init.cc setinterface.cc

include $(top_srcdir)/build_shared/Makefile_build_gensrc.am_fragment

lib_LTLIBRARIES = libgconfmm-2.6.la
libgconfmm_2_6_la_SOURCES = $(files_all_cc)
libgconfmm_2_6_la_LDFLAGS = $(common_ldflags)
libgconfmm_2_6_la_LIBADD = $(GCONFMM_LIBS)

EXTRA_DIST = $(files_extra_h_private)

