## Copyright (c) 2001
## The libgnomemm development team.

SUBDIRS			= private

sublib_name		= libgnomemm
sublib_namespace	= Gnome
sublib_cflags		= $(LIBGNOMEMM_CFLAGS)

files_extra_h	= init.h wrap_init.h
files_extra_cc = init.cc

include $(top_srcdir)/build_shared/Makefile_build_gensrc.am_fragment

lib_LTLIBRARIES			= libgnomemm-2.6.la
libgnomemm_2_6_la_SOURCES	= $(files_all_cc)
libgnomemm_2_6_la_LDFLAGS	= $(common_ldflags)
libgnomemm_2_6_la_LIBADD	= $(LIBGNOMEMM_LIBS)

