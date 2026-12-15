applet_programs += {'accessx-status': executable('accessx-status-applet',
	'applet.c',
	include_directories: root_inc,
	dependencies: [applet_deps, x11_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
icon_files += files('pixmaps/ax-applet.png')
server_files += files('GNOME_AccessxStatusApplet.server.in.in')
ui_files += files('GNOME_AccessxApplet.xml')
manuals += {'accessx-status': 'accessx-status/docs'}
install_subdir('pixmaps',
	install_dir: pixmapdir / 'accessx-status-applet',
	exclude_files: 'ax-applet.png',
	strip_directory: true,
)
