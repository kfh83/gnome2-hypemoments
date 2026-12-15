applet_programs += {'trashapplet': executable('trashapplet',
	'src/eel-extension.c',
	'src/trash-monitor.c',
	'src/trashapplet.c',
	include_directories: root_inc,
	dependencies: [applet_deps, glade_dep, vfs_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
server_files += files('GNOME_Panel_TrashApplet.server.in.in')
ui_files += files('GNOME_Panel_TrashApplet.xml')
manuals += {'trashapplet': 'trashapplet/docs'}
