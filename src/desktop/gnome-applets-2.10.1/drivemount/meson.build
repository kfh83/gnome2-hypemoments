applet_programs += {'drivemount': executable('drivemount_applet2',
	'drive-button.c',
	'drive-list.c',
	'drivemount.c',
	include_directories: root_inc,
	dependencies: [applet_deps, vfs_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
schema_files += files('drivemount.schemas.in')
server_files += files('GNOME_DriveMountApplet.server.in.in')
ui_files += files('GNOME_DriveMountApplet.xml')
manuals += {'drivemount': 'drivemount/help'}
