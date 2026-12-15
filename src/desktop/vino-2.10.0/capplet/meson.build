vino_capplet_cflags = [
	'-DVINO_LOCALEDIR="@0@"'.format(localedir),
	'-DVINO_GLADEDIR="@0@"'.format(datadir / 'gnome/vino'),
	'-DVINO_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
]

executable('vino-preferences',
	[
		'vino-preferences.c',
		'vino-url.c',
	],
	include_directories: [top_inc],
	c_args: vino_capplet_cflags,
	dependencies: vino_capplet_deps,
	install: true,
	install_rpath: install_rpath,
)

install_data('vino-preferences.glade', install_dir: datadir / 'gnome/vino')

i18n.merge_file(
	input: 'vino-preferences.desktop.in',
	output: 'vino-preferences.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)
