importer_idl = custom_target('GNOME_Evolution_Importer-idl',
	input: 'GNOME_Evolution_Importer.idl',
	output: [
		'GNOME_Evolution_Importer.h',
		'GNOME_Evolution_Importer-common.c',
		'GNOME_Evolution_Importer-skels.c',
		'GNOME_Evolution_Importer-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', meson.current_source_dir(),
		idl_includes,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
	install: true,
	install_dir: [privincludedir / 'importer', false, false, false],
)

libevolution_importer = shared_library('evolution-importer',
	[
		'evolution-intelligent-importer.c',
		'evolution-importer-client.c',
		'evolution-importer-listener.c',
		'evolution-importer.c',
		'intelligent.c',
	],
	importer_idl,
	link_with: [libeutil],
	include_directories: [top_inc, shell_inc],
	c_args: [
		'-DG_LOG_DOMAIN="Evolution-Importer"',
		'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

install_headers(
	'evolution-intelligent-importer.h',
	'evolution-importer-client.h',
	'evolution-importer-listener.h',
	'evolution-importer.h',
	subdir: 'evolution-' + base_version / 'importer',
)
install_data('GNOME_Evolution_Importer.idl', install_dir: idldir)
install_data('import.glade', install_dir: gladedir)
