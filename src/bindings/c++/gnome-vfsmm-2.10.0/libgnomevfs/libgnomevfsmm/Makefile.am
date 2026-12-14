## Copyright (c) 2001
## The gnome-vfsmm development team.

SUBDIRS = private

sublib_name		= libgnomevfsmm
sublib_libname = gnome-vfsmm-2.6
sublib_libversion = $(LIBGNOMEVFSMM_SO_VERSION)
sublib_namespace	= Vfs
sublib_cflags		= $(LIBGNOMEVFSMM_CFLAGS)
sublib_topdir = libgnomevfs


files_extra_h	= \
  init.h \
  application-registry.h \
  directory-handle.h \
  handle.h \
  exception.h \
  wrap_init.h \
  monitor-handle.h \
  mime-handlers.h \
  private.h \
  transfer.h \
  types.h \
  async.h \
  utils.h \
  dns-sd.h

files_extra_cc = \
  init.cc \
  private.cc \
  application-registry.cc \
  directory-handle.cc \
  handle.cc \
  exception.cc \
  monitor-handle.cc \
  mime-handlers.cc \
  transfer.cc \
  async.cc \
  utils.cc \
  dns-sd.cc

include $(top_srcdir)/build_shared/Makefile_build_gensrc.am_fragment

lib_LTLIBRARIES = libgnomevfsmm-2.6.la
libgnomevfsmm_2_6_la_SOURCES	= $(files_all_cc)
libgnomevfsmm_2_6_la_LDFLAGS	= $(common_ldflags)
libgnomevfsmm_2_6_la_LIBADD	= $(LIBGNOMEVFSMM_LIBS)

