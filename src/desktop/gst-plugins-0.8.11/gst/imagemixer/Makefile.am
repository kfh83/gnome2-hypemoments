plugin_LTLIBRARIES = libgstimagemixer.la

libgstimagemixer_la_SOURCES = \
	mixer.c \
	mixerpad.c \
	blend.c \
	plugin.c

libgstimagemixer_la_CFLAGS = $(GST_CFLAGS)
libgstimagemixer_la_LIBADD = 
libgstimagemixer_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

noinst_HEADERS = \
	mixer.h \
	mixerpad.h \
	blend.h

EXTRA_DIST = \
	README \
	test-dvd-subtitle.sh
