# plugindir is set in configure

plugin_LTLIBRARIES = libgstspc.la

libgstspc_la_SOURCES = gstspc.c APU.Asm DSP.Asm SPC700.Asm

%.o: %.Asm
	$(NASM) -f elf -O1 -o $@ $<

# flags used to compile this filter
# we use the GST_LIBS flags because we might be using plug-in libs
libgstspc_la_CFLAGS = $(GST_CFLAGS)
libgstspc_la_LIBADD = APU.o DSP.o SPC700.o
libgstspc_la_LDFLAGS = $(GST_PLUGIN_LDFLAGS) -no-undefined

# headers we need but don't want installed
noinst_HEADERS = gstspc.h APU.h DSP.h SNESAPU.h SPC700.h Types.h spc.h APU.Inc DSP.Inc Macro.Inc SPC700.Inc
