plugin_LTLIBRARIES = libx264.la

libx264_la_SOURCES = \
	plugin.c \
	x264enc.c

libx264_la_CFLAGS = $(GST_CFLAGS) $(X264_CFLAGS)
libx264_la_LIBADD = $(X264_LIBS)
libx264_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

noinst_HEADERS = \
	x264enc.h
