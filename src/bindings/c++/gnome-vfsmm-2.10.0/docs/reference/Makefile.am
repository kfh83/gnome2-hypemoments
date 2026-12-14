
doxygen_configfile = Doxyfile
web_path_reference = /home/groups/g/gt/gtkmm/htdocs/gtkmm2DONTUPLOADTHIS/reference

EXTRA_DIST	= README $(doxygen_configfile)


gnome-vfsmm-reference: $(doxygen_configfile)
	doxygen $(doxygen_configfile)

gnome-vfsmm-reference-html: gnome-vfsmm-reference

gnome-vfsmm-reference-html.tar.gz: gnome-vfsmm-reference-html
	tar -cf - $< | gzip > $@


post-html: gnome-vfsmm-reference
	(cd html && tar -cf - *.html *.gif *.css | gzip -3 | \
	 ssh $$SSH_OPT $$USER@gtkmm.sourceforge.net "cd $(web_path_reference)/html ; gunzip | tar -xvf - ; chmod a+r,g+w * ; chgrp gtkmm *")


all-local: gnome-vfsmm-reference

clean-local:
	-rm -rf html
	-rm -f gnome-vfsmm-reference-html.tar.gz

