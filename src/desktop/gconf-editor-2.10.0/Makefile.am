SUBDIRS = data src po docs

EXTRA_DIST = \
	intltool-extract.in		\
	intltool-merge.in		\
	intltool-update.in

# ignore scrollkeeper files, which will legitimately exist after uninstall.
distuninstallcheck_listfiles = find . -type f -print | grep -v scrollkeeper

DISTCLEANFILES = \
  intltool-extract \
  intltool-merge \
  intltool-update
