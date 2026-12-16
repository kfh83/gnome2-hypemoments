shell_inc = include_directories('.')

shell_idls = [
	'Evolution-ConfigControl.idl',
	'Evolution-Component.idl',
	'Evolution-Offline.idl',
	'Evolution-Shell.idl',
	'Evolution-Wizard.idl',
	'Evolution-common.idl',
	'Evolution.idl',
]

shell_idl = custom_target('Evolution-idl',
	input: 'Evolution.idl',
	depend_files: shell_idls,
	output: [
		'Evolution.h',
		'Evolution-common.c',
		'Evolution-skels.c',
		'Evolution-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', meson.current_source_dir(),
		idl_includes,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
	install: true,
	install_dir: [privincludedir / 'shell', false, false, false],
)

dataserver_idl = custom_target('Evolution-DataServer-idl',
	input: eds_idldir / 'Evolution-DataServer.idl',
	output: [
		'Evolution-DataServer.h',
		'Evolution-DataServer-common.c',
		'Evolution-DataServer-skels.c',
		'Evolution-DataServer-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', meson.current_source_dir(),
		'-I', eds_idldir,
		idl_includes,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

shell_marshal = gnome.genmarshal('e-shell-marshal',
	sources: 'e-shell-marshal.list',
	prefix: 'e_shell_marshal',
)

subdir('importer')

shell_c_args = [
	'-DEVOLUTION_IMAGES="' + imagesdir + '"',
	'-DEVOLUTION_LOCALEDIR="' + localedir + '"',
	'-DEVOLUTION_DATADIR="' + datadir + '"',
	'-DEVOLUTION_GLADEDIR="' + gladedir + '"',
	'-DEVOLUTION_HELPDIR="' + evolutionhelpdir + '"',
	'-DEVOLUTION_UIDIR="' + evolutionuidir + '"',
	'-DEVOLUTION_TOOLSDIR="' + privlibexecdir + '"',
	'-DPREFIX="' + prefix + '"',
	'-DSYSCONFDIR="' + sysconfdir + '"',
	'-DDATADIR="' + datadir + '"',
	'-DLIBDIR="' + datadir + '"',
	'-DG_LOG_DOMAIN="evolution-shell"',
]

libeshell = shared_library('eshell',
	[
		'e-shell-corba-icon-utils.c',
		'e-shell-utils.c',
		'e-user-creatable-items-handler.c',
		'evolution-config-control.c',
		'evolution-shell-component-utils.c',
		'evolution-wizard.c',
	],
	shell_idl,
	shell_marshal,
	link_with: [libeutil, libemiscwidgets],
	include_directories: [top_inc, include_directories('../widgets'), widgets_misc_inc],
	c_args: shell_c_args,
	dependencies: common_deps,
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)

evolution_exe = executable('evolution-' + base_version,
	[
		'e-component-registry.c',
		'e-config-upgrade.c',
		'e-corba-config-page.c',
		'e-history.c',
		'e-shell-folder-title-bar.c',
		'e-shell-importer.c',
		'e-shell-offline-handler.c',
		'e-shell-settings-dialog.c',
		'e-shell-startup-wizard.c',
		'e-shell-window-commands.c',
		'e-shell-window.c',
		'e-shell.c',
		'e-sidebar.c',
		'es-event.c',
		'es-menu.c',
		'main.c',
	],
	shell_idl[0],
	dataserver_idl,
	link_with: [libeshell, libevolution_importer, libetimezonedialog, libemiscwidgets, libeutil],
	include_directories: [top_inc, include_directories('../widgets'), widgets_misc_inc],
	c_args: shell_c_args,
	dependencies: common_deps,
	export_dynamic: true,
	install: true,
	install_rpath: install_rpath,
)

install_symlink('evolution',
	pointing_to: 'evolution-' + base_version,
	install_dir: get_option('bindir'),
)

install_headers(
	'e-shell-corba-icon-utils.h',
	'e-shell-utils.h',
	'e-user-creatable-items-handler.h',
	'evolution-config-control.h',
	'evolution-shell-component-utils.h',
	'evolution-wizard.h',
	subdir: 'evolution-' + base_version / 'shell',
)
install_data(shell_idls, install_dir: idldir)
install_data('shell-errors.xml', install_dir: errordir)
install_data('e-active-connection-dialog.glade', 'evolution-startup-wizard.glade', install_dir: gladedir)

shell_server_in = configure_file(
	input: 'GNOME_Evolution_Shell.server.in.in',
	output: 'GNOME_Evolution_Shell.server.in',
	configuration: server_conf,
)
custom_target('GNOME_Evolution_Shell.server',
	input: shell_server_in,
	output: 'GNOME_Evolution_Shell_' + base_version + '.server',
	command: [intltool_merge, '-o', '-u', '-q', po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: serverdir,
)

shell_schema = custom_target('apps_evolution_shell.schemas',
	input: 'apps_evolution_shell.schemas.in.in',
	output: 'apps_evolution_shell-' + base_version + '.schemas',
	command: [merge_xml, msgfmt, po_dir, '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: schemadir,
)
meson.add_install_script(
	install_schemas, gconftool.full_path(),
	sysconfdir,
	schemadir / ('apps_evolution_shell-' + base_version + '.schemas'),
	skip_if_destdir: true,
)
