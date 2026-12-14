install_data('GNOME_Panel.idl', install_dir: datadir / 'idl/gnome-panel-2.0')

panel_idl = custom_target(
	input: 'GNOME_Panel.idl',
	output: ['GNOME_Panel.h', 'GNOME_Panel-common.c', 'GNOME_Panel-skels.c', 'GNOME_Panel-stubs.c'],
	command: [
		orbit_idl, '--output-dir', '@OUTDIR@',
		'-I', dependency('libbonobo-2.0').get_variable('idldir'),
		'-I', dependency('bonobo-activation-2.0').get_variable('idldir'),
		'@INPUT@',
	],
	install: true,
	install_dir: [includedir / 'panel-2.0', false, false, false],
)
idl_inc = include_directories('.')
