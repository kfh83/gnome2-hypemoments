ab_imp_c_args = [
	'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
	'-DEVOLUTION_SOUNDDIR="' + soundsdir + '"',
	'-DG_LOG_DOMAIN="Evolution-Importer"',
]

shared_module('evolution-addressbook-vcard-importer',
	'evolution-vcard-importer.c',
	shell_idl[0],
	importer_idl[0],
	link_with: [libevolution_importer, libeutil],
	include_directories: [top_inc, shell_inc, include_directories('..')],
	c_args: ab_imp_c_args,
	dependencies: common_deps,
	install: true,
	install_dir: importersdir,
	install_rpath: install_rpath,
)

shared_module('evolution-addressbook-ldif-importer',
	'evolution-ldif-importer.c',
	shell_idl[0],
	importer_idl[0],
	link_with: [libevolution_importer, libeutil],
	include_directories: [top_inc, shell_inc, include_directories('..')],
	c_args: ab_imp_c_args,
	dependencies: common_deps,
	install: true,
	install_dir: importersdir,
	install_rpath: install_rpath,
)

foreach srv : ['GNOME_Evolution_Addressbook_LDIF_Importer', 'GNOME_Evolution_Addressbook_VCard_Importer']
	srv_in = configure_file(
		input: srv + '.server.in.in',
		output: srv + '.server.in',
		configuration: server_conf,
	)
	custom_target(srv + '.server',
		input: srv_in,
		output: srv + '_' + base_version + '.server',
		command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
		install: true,
		install_dir: serverdir,
	)
endforeach
