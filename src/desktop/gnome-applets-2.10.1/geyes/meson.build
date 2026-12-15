applet_programs += {'geyes': executable('geyes_applet2',
	'geyes.c',
	'themes.c',
	c_args: '-DGEYES_THEMES_DIR="@0@/"'.format(pkgdatadir / 'geyes'),
	include_directories: root_inc,
	dependencies: [applet_deps, math_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)}
icon_files += files('gnome-eyes.png')
schema_files += files('geyes.schemas.in')
server_files += files('GNOME_GeyesApplet.server.in.in')
ui_files += files('GNOME_GeyesApplet.xml')
manuals += {'geyes': 'geyes/docs'}
install_subdir('themes', install_dir: pkgdatadir / 'geyes', strip_directory: true)
