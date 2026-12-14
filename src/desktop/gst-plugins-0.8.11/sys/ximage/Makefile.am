
plugin_LTLIBRARIES = libgstximagesink.la

libgstximagesink_la_SOURCES =  gstximageplugin.c ximagesrc.c ximagesink.c ximageutil.c
libgstximagesink_la_CFLAGS = $(GST_CFLAGS) $(X_CFLAGS) $(XFIXES_CFLAGS) \
	$(XDAMAGE_CFLAGS)
libgstximagesink_la_LIBADD = $(X_LIBS) $(XSHM_LIBS) $(XFIXES_LIBS) \
	$(XDAMAGE_LIBS) \
	$(top_builddir)/gst-libs/gst/libgstinterfaces-$(GST_MAJORMINOR).la
libgstximagesink_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

noinst_HEADERS = ximagesink.h ximagesrc.h ximageutil.h

