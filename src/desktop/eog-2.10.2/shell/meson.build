eog_exe = executable(
	'eog',
	'eog-window.c',
	'eog-preferences.c',
	'main.c',
	'session.c',
	'util.c',
	libeog_marshal[1],
	include_directories: [root_inc, libeog_inc, jpegutils_inc],
	c_args: [
		'-DGNOMELOCALEDIR="@0@"'.format(localedir),
		'-DHAVE_COLLECTION',
		'-DDATADIR="@0@"'.format(datadir),
		'-DEOG_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	],
	link_with: [libeog, libeog_jpegutils],
	dependencies: eog_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('eog-gtk-ui.xml', install_dir: datadir / 'eog')
