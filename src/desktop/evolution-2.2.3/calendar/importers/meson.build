shared_module('evolution-calendar-importers',
	[
		'icalendar-importer.c',
		'main.c',
	],
	shell_idl[0],
	importer_idl[0],
	link_with: [libevolution_importer, libeutil, libeshell],
	include_directories: [top_inc, shell_inc, include_directories('..')],
	c_args: [
		'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
		'-DEVOLUTION_SOUNDDIR="' + soundsdir + '"',
		'-DG_LOG_DOMAIN="Evolution-Importer"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: privlibdir / 'evolution-calendar-importers',
	install_rpath: install_rpath,
)

cal_imp_server_in = configure_file(
	input: 'GNOME_Evolution_Calendar_Importer.server.in.in',
	output: 'GNOME_Evolution_Calendar_Importer.server.in',
	configuration: server_conf,
)
custom_target('GNOME_Evolution_Calendar_Importer.server',
	input: cal_imp_server_in,
	output: 'GNOME_Evolution_Calendar_Importer_' + base_version + '.server',
	command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: serverdir,
)
