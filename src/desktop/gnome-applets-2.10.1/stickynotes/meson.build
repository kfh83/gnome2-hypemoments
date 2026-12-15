applet_programs += {'stickynotes': executable('stickynotes_applet',
	'stickynotes.c',
	'stickynotes_applet.c',
	'stickynotes_applet_callbacks.c',
	'stickynotes_callbacks.c',
	'util.c',
	c_args: '-DSTICKYNOTES_ICONDIR="@0@"'.format(pixmapdir / 'stickynotes'),
	include_directories: root_inc,
	dependencies: [applet_deps, glade_dep, wnck_dep, xml_dep, x11_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
glade_files += files('stickynotes.glade')
schema_files += files('stickynotes.schemas.in')
server_files += files('GNOME_StickyNotesApplet.server.in.in')
ui_files += files('GNOME_StickyNotesApplet.xml')
manuals += {'stickynotes_applet': 'stickynotes/docs'}
install_subdir('pixmaps', install_dir: pixmapdir / 'stickynotes', strip_directory: true)
