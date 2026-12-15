desktop_in = configure_file(
	input: 'gedit.desktop.in.in',
	output: 'gedit.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
i18n.merge_file(
	input: desktop_in,
	output: 'gedit.desktop',
	type: 'desktop',
	po_dir: po_dir,
	install: true,
	install_dir: datadir / 'applications',
)

custom_target(
	'gedit.keys',
	input: 'gedit.keys.in',
	output: 'gedit.keys',
	command: [
		intltool_merge, '--keys-style', '--utf8', '--quiet',
		'--cache=@PRIVATE_DIR@/cache',
		po_dir, '@INPUT@', '@OUTPUT@',
	],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: datadir / 'mime-info',
)

schemas = custom_target(
	'gedit.schemas',
	input: 'gedit.schemas.in',
	output: 'gedit.schemas',
	command: [
		intltool_merge, '--schemas-style', '--utf8', '--quiet',
		'--cache=@PRIVATE_DIR@/cache',
		po_dir, '@INPUT@', '@OUTPUT@',
	],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

server_in = configure_file(
	input: 'GNOME_Gedit.server.in.in',
	output: 'GNOME_Gedit.server.in',
	configuration: {'BONOBODIR': libdir / 'bonobo'},
)
custom_target(
	'GNOME_Gedit.server',
	input: server_in,
	output: 'GNOME_Gedit.server',
	command: [
		intltool_merge, '--oaf-style', '--utf8', '--quiet',
		'--cache=@PRIVATE_DIR@/cache',
		po_dir, '@INPUT@', '@OUTPUT@',
	],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

configure_file(
	input: 'gedit.pc.in',
	output: 'gedit-@0@.pc'.format(gedit_major),
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
		'GEDIT_MAJOR': gedit_major,
	},
	install: true,
	install_dir: libdir / 'pkgconfig',
)

install_man('gedit.1')
install_data('gedit.applications', install_dir: datadir / 'application-registry')
