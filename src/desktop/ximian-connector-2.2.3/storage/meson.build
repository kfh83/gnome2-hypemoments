storage_c_args = [
	'-DG_LOG_DOMAIN="evolution-exchange-storage"',
	'-DPREFIX="' + prefix + '"',
	'-DSYSCONFDIR="' + sysconfdir + '"',
	'-DDATADIR="' + datadir + '"',
	'-DLIBDIR="' + datadir + '"',
	'-DCONNECTOR_GLADEDIR="' + gladedir + '"',
	'-DCONNECTOR_IMAGESDIR="' + imagesdir + '"',
	'-DCONNECTOR_UIDIR="' + uidir + '"',
	'-DCONNECTOR_LOCALEDIR="' + localedir + '"',
]

storage_inc = [
	top_inc, lib_inc, xntlm_inc, mail_inc, shell_inc, camel_inc, cal_inc,
	include_directories('../addressbook'),
]

executable('evolution-exchange-storage',
	[
		'e-folder-exchange.c',
		'exchange-account.c',
		'exchange-autoconfig-wizard.c',
		'exchange-change-password.c',
		'exchange-component.c',
		'exchange-config-listener.c',
		'exchange-delegates-user.c',
		'exchange-delegates.c',
		'exchange-folder-size.c',
		'exchange-hierarchy-favorites.c',
		'exchange-hierarchy-foreign.c',
		'exchange-hierarchy-gal.c',
		'exchange-hierarchy-somedav.c',
		'exchange-hierarchy-webdav.c',
		'exchange-hierarchy.c',
		'exchange-migrate.c',
		'exchange-offline-handler.c',
		'exchange-offline-listener.c',
		'exchange-oof.c',
		'exchange-permissions-dialog.c',
		'exchange-storage.c',
		'main.c',
		'xc-backend-view.c',
		'xc-commands.c',
		'../camel/camel-stub-marshal.c',
	],
	lib_gen_headers,
	e_shell_marshal[1],
	link_with: [
		libfoldertree,
		libexchangemail,
		libexchangeaddressbook,
		libexchangecalendar,
		libexchange,
		libxntlm,
	],
	include_directories: storage_inc,
	c_args: storage_c_args,
	dependencies: exchange_storage_deps,
	install: true,
	install_dir: evo_privlibexecdir,
	install_rpath: install_rpath,
)

executable('ximian-connector-setup-' + base_version,
	[
		'ximian-connector-setup.c',
		'exchange-autoconfig-wizard.c',
	],
	lib_gen_headers,
	e_shell_marshal[1],
	link_with: [libexchange, libxntlm],
	include_directories: storage_inc,
	c_args: storage_c_args,
	dependencies: exchange_storage_deps,
	install: true,
	install_dir: bindir,
	install_rpath: install_rpath,
)

server_conf = configuration_data()
server_conf.set('CONNECTOR_PATH', evo_privlibexecdir)
server_conf.set('IMAGESDIR', imagesdir)
server_conf.set('BASE_VERSION', base_version)

server_in = configure_file(
	input: 'GNOME_Evolution_Exchange_Storage.server.in.in',
	output: 'GNOME_Evolution_Exchange_Storage.server.in',
	configuration: server_conf,
)

custom_target('GNOME_Evolution_Exchange_Storage.server',
	input: server_in,
	output: 'GNOME_Evolution_Exchange_Storage_' + base_version + '.server',
	command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: serverdir,
)

install_data(
	'connector.png',
	'connector-mini.png',
	'exchange-delegates-48.png',
	'exchange-oof-48.png',
	install_dir: imagesdir,
)

install_data(
	'exchange-autoconfig-wizard.glade',
	'exchange-change-password.glade',
	'exchange-delegates.glade',
	'exchange-oof.glade',
	'exchange-permissions-dialog.glade',
	'exchange-folder-tree.glade',
	'exchange-passwd-expiry.glade',
	install_dir: gladedir,
)

install_data('ximian-connector.xml', install_dir: uidir)
