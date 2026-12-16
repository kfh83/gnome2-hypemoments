subdir('libvncserver')

vino_marshal = gnome.genmarshal('vino-marshal',
	sources: 'vino-marshal.list',
	prefix: 'vino_marshal',
)

vino_enums = gnome.mkenums_simple('vino-enums',
	sources: ['vino-server.h', 'vino-prompt.h'],
	identifier_prefix: 'Vino',
	symbol_prefix: 'vino',
)

vino_corba = custom_target('vino-corba',
	input: 'GNOME_RemoteDesktop.idl',
	output: [
		'GNOME_RemoteDesktop.h',
		'GNOME_RemoteDesktop-common.c',
		'GNOME_RemoteDesktop-skels.c',
	],
	command: [
		orbit_idl,
		'--nostubs',
		'-I', bonobo_activation_idl,
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

vino_server_cflags = [
	'-DVINO_LOCALEDIR="@0@"'.format(localedir),
	'-DVINO_ICONDIR="@0@"'.format(datadir / 'pixmaps'),
	'-DVINO_CLIENTDIR="@0@"'.format(datadir / 'gnome/vino'),
	'-DVINO_GLADEDIR="@0@"'.format(datadir / 'gnome/vino'),
]

executable('vino-server',
	[
		'vino-cursor.c',
		'vino-fb.c',
		'vino-input.c',
		'vino-main.c',
		'vino-prefs.c',
		'vino-prompt.c',
		'vino-server.c',
		'vino-shell.c',
		'vino-util.c',
		vino_marshal,
		vino_enums,
		vino_corba,
	],
	link_with: libvncserver,
	include_directories: [top_inc, include_directories('libvncserver')],
	c_args: vino_server_cflags,
	dependencies: vino_server_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

install_data('vino-prompt.glade', install_dir: datadir / 'gnome/vino')

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')

server_conf = configuration_data()
server_conf.set('LIBEXECDIR', libexecdir)
server_in = configure_file(
	input: 'GNOME_RemoteDesktop.server.in.in',
	output: 'GNOME_RemoteDesktop.server.in',
	configuration: server_conf,
)

custom_target(
	input: server_in,
	output: 'GNOME_RemoteDesktop.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

custom_target(
	input: 'vino-server.schemas.in',
	output: 'vino-server.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	find_program('install-schemas'),
	find_program('gconftool-2').full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/vino-server.schemas',
	skip_if_destdir: true,
)
