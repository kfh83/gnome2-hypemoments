SUBDIRS = src icons help po packaging

EXTRA_DIST =                \
	MAINTAINERS         \
	intltool-extract.in \
	intltool-merge.in   \
	intltool-update.in

# ignore scrollkeeper files, which will legitimately exist after uninstall.
distuninstallcheck_listfiles = find . -type f -print | grep -v scrollkeeper | grep -v omf

DISTCLEANFILES =		\
	intltool-extract	\
	intltool-merge		\
	intltool-update
