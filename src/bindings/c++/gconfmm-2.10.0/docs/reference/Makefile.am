
doxygen_configfile = Doxyfile
web_path_reference = /home/groups/g/gt/gtkmm/htdocs/gtkmm2DONTUPLOADTHIS/reference

EXTRA_DIST	= README $(doxygen_configfile)


gconfmm-reference: $(doxygen_configfile)
	doxygen $(doxygen_configfile)

gconfmm-reference-html: gconfmm-reference

gconfmm-reference-html.tar.gz: gconfmm-reference-html
	tar -cf - $< | gzip > $@


post-html: gconfmm-reference
	(cd html && tar -cf - *.html *.gif *.css | gzip -3 | \
	 ssh $$SSH_OPT $$USER@gtkmm.sourceforge.net "cd $(web_path_reference)/html ; gunzip | tar -xvf - ; chmod a+r,g+w * ; chgrp gtkmm *")


all-local: gconfmm-reference

clean-local:
	-rm -rf html
	-rm -f gconfmm-reference-html.tar.gz

