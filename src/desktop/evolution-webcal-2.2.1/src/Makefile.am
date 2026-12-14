## Process this file with automake to produce Makefile.in


INCLUDES = \
	-DGNOMELOCALEDIR=\""$(localedir)"\" \
	$(EVOLUTION_WEBCAL_CFLAGS)

libexec_PROGRAMS = evolution-webcal

evolution_webcal_SOURCES = \
	evolution-webcal-main.c evolution-webcal-main.h \
	evolution-webcal-notify.c evolution-webcal-notify.h

evolution_webcal_LDADD = \
	$(EVOLUTION_WEBCAL_LIBS)

MAINTAINERCLEANFILES = \
	Makefile.in

