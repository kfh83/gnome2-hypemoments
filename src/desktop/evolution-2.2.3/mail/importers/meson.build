libevolution_mail_importers = shared_library('evolution-mail-importers',
	[
		'mail-importer.c',
		'elm-importer.c',
		'pine-importer.c',
		'netscape-importer.c',
		'evolution-outlook-importer.c',
		'evolution-mbox-importer.c',
	],
	shell_idl[0],
	importer_idl[0],
	link_with: [libevolution_importer, libeutil, libfilter, libeshell],
	include_directories: [top_inc, shell_inc, include_directories('..')],
	c_args: [
		'-DG_LOG_DOMAIN="evolution-mail-importer"',
		'-DEVOLUTION_PRIVDATADIR="' + privdatadir + '"',
	],
	dependencies: common_deps,
	override_options: ['b_lundef=false'],
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

mail_imp_server_in = configure_file(
	input: 'GNOME_Evolution_Mail_Importers.server.in.in',
	output: 'GNOME_Evolution_Mail_Importers.server.in',
	configuration: server_conf,
)
custom_target('GNOME_Evolution_Mail_Importers.server',
	input: mail_imp_server_in,
	output: 'GNOME_Evolution_Mail_Importers_' + base_version + '.server',
	command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: serverdir,
)
