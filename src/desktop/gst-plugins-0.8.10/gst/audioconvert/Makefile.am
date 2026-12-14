plugin_LTLIBRARIES = libgstaudioconvert.la

libgstaudioconvert_la_SOURCES = \
	gstaudioconvert.c \
	gstchannelmix.c \
	bufferframesconvert.c \
	plugin.c

libgstaudioconvert_la_CFLAGS = $(GST_CFLAGS)
libgstaudioconvert_la_LIBADD =
libgstaudioconvert_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS)

noinst_HEADERS = \
	gstchannelmix.h \
	plugin.h


# we want both core plugins and our plugins in our temporary registry
TESTS_ENVIRONMENT=\
        G_DEBUG=fatal_warnings \
        GST_PLUGIN_PATH=$(top_builddir):$(GST_LIB_DIR)/.. \
        GST_REGISTRY=$(top_builddir)/gst/audioconvert/test-registry.xml

TESTS = $(GST_TOOLS_DIR)/gst-register-$(GST_MAJORMINOR) channelmixtest
noinst_PROGRAMS = channelmixtest

channelmixtest_CFLAGS = $(GST_CFLAGS)
channelmixtest_LDADD = libgstaudioconvert.la $(top_builddir)/gst-libs/gst/audio/libgstaudio.la
channelmixtest_LDFLAGS = $(GST_LIBS)

DISTCLEANFILES = test-registry.xml
