applet_programs += {'charpick': executable('charpick_applet2',
	'charpick.c',
	'properties.c',
	include_directories: root_inc,
	dependencies: [applet_deps],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
icon_files += files('charpick.png')
schema_files += files('charpick.schemas.in')
server_files += files('GNOME_CharpickerApplet.server.in.in')
ui_files += files('GNOME_CharpickerApplet.xml')
manuals += {'char-palette': 'charpick/help'}
