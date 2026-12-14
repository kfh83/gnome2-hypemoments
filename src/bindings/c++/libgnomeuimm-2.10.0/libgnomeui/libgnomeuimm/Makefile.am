## Copyright (c) 2001
## The libgnomeuimm development team.

SUBDIRS			= private

sublib_name		= libgnomeuimm
sublib_libname		= libgnomeuimm-2.6
sublib_libversion	= $(LIBGNOMEUIMM_SO_VERSION)
sublib_namespace	= UI
sublib_cflags		= $(LIBGNOMEUIMM_CFLAGS)
sublib_topdir		= libgnomeui

files_extra_h		= app-callback.h app-helper.h init.h types.h stock.h ui-items-icon.h ui-items-derived.h ui-items-stock.h
files_extra_cc		= app-callback.cc app-helper.cc init.cc stock.cc ui-items-icon.cc ui-items-derived.cc ui-items-stock.cc

include $(top_srcdir)/build_shared/Makefile_build_gensrc.am_fragment

lib_LTLIBRARIES			= libgnomeuimm-2.6.la
libgnomeuimm_2_6_la_SOURCES	= $(files_all_cc)
libgnomeuimm_2_6_la_LDFLAGS	= $(common_ldflags)
libgnomeuimm_2_6_la_LIBADD	= $(LIBGNOMEUIMM_LIBS)

