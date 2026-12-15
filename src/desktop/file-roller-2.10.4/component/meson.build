shared_module(
	'file-roller-component',
	'file-roller-component.c',
	'libmain.c',
	include_directories: [root_inc],
	c_args: ['-DDATADIR="@0@"'.format(datadir)],
	dependencies: fr_deps,
	install: true,
	install_dir: libdir / 'bonobo',
	install_rpath: install_rpath,
)

server_in = configure_file(
	input: 'File_Roller_Component.server.in.in',
	output: 'File_Roller_Component.server.in',
	configuration: {'BONOBODIR': libdir / 'bonobo'},
)
custom_target(
	'File_Roller_Component.server',
	input: server_in,
	output: 'File_Roller_Component.server',
	command: [
		intltool_merge, '--oaf-style', '--utf8', '--quiet',
		'--cache=@PRIVATE_DIR@/cache',
		po_dir, '@INPUT@', '@OUTPUT@',
	],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: libdir / 'bonobo/servers',
)
