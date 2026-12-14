plugin_LTLIBRARIES = libgstvideo4linuxradio.la

libgstvideo4linuxradio_la_SOURCES = \
	gstv4lradiobin.c \
	gstv4lradiotuner.c \
	gstv4lradio.c \
	v4lradio_calls.c 

libgstvideo4linuxradio_la_CFLAGS = $(GST_CFLAGS)

libgstvideo4linuxradio_la_LIBADD = \
	$(top_builddir)/gst-libs/gst/libgstinterfaces-@GST_MAJORMINOR@.la

libgstvideo4linuxradio_la_LDFLAGS = \
	$(GST_PLUGIN_LDFLAGS) 

noinst_HEADERS = \
	gstv4lradiobin.h \
	gstv4lradiotuner.h \
	v4lradio_calls.h 
