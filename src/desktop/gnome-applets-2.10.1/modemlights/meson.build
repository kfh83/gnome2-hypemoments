applet_programs += {'modemlights': executable('modem_applet',
	'dial-up.c',
	'modem-applet.c',
	include_directories: root_inc,
	dependencies: [applet_deps, glade_dep, gio_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
glade_files += files('modemlights.glade')
icon_files += files('gnome-modem.png')
server_files += files('GNOME_ModemLights.server.in.in')
ui_files += files('GNOME_ModemLights.xml')
