clock_sources = files('clock.c')
if ecal_dep.found()
	clock_sources += files('calendar-client.c', 'calendar-sources.c')
endif
applet_programs += {name: executable('clock-applet', clock_sources,
	c_args: standard_args,
	include_directories: root_inc,
	dependencies: [applet_dep, ecal_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libexecdir,
)}
install_data('GNOME_ClockApplet.xml', install_dir: uidir)
