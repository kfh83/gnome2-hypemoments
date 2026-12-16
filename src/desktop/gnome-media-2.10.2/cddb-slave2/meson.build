cddb_corba = custom_target('cddb-corba',
	input: 'GNOME_Media_CDDBSlave2.idl',
	output: [
		'GNOME_Media_CDDBSlave2.h',
		'GNOME_Media_CDDBSlave2-common.c',
		'GNOME_Media_CDDBSlave2-skels.c',
		'GNOME_Media_CDDBSlave2-stubs.c',
	],
	command: [
		orbit_idl,
		'-I', libbonobo_idl,
		'-I', bonobo_activation_idl,
		'-I', meson.current_source_dir(),
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
)

install_data('GNOME_Media_CDDBSlave2.idl', install_dir: datadir / 'idl')

cddb_cflags = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DG_LOG_DOMAIN="CDDBSlave2"',
]

cddb_deps = [
	glib_dep,
	gtk_dep,
	gconf_dep,
	orbit_dep,
	libbonobo_dep,
	bonobo_activation_dep,
	libgnome_dep,
	libgnomeui_dep,
]

cddb_inc = include_directories('.')

libgnomemedia_cddb = static_library('gnomemedia-cddbslave2',
	cddb_corba,
	include_directories: [top_inc],
	c_args: cddb_cflags,
	dependencies: cddb_deps,
)

libcddb_private = static_library('cddb-slave2-private',
	['cddb-slave-private.c', cddb_corba[0]],
	include_directories: [top_inc],
	c_args: cddb_cflags,
	dependencies: cddb_deps,
)

install_headers('cddb-slave-client.h', subdir: 'cddb-slave2')

libcddb_slave2 = shared_library('cddb-slave2',
	['cddb-slave-client.c', cddb_corba[0]],
	link_with: [libgnomemedia_cddb, libcddb_private],
	include_directories: [top_inc],
	c_args: cddb_cflags,
	dependencies: cddb_deps,
	version: '0.0.0',
	soversion: '0',
	install: true,
	install_rpath: install_rpath,
)

gnet_sources = [
	'gnet-private.c',
	'iochannel.c',
	'inetaddr.c',
	'socks.c',
	'socks-private.c',
	'tcp.c',
]

executable('cddb-slave2-properties',
	['cddb-slave-capplet.c'] + gnet_sources,
	include_directories: [top_inc],
	c_args: cddb_cflags,
	dependencies: cddb_deps,
	install: true,
	install_rpath: install_rpath,
)

executable('CDDBSlave2',
	['cddb-slave.c', 'cddb-parser.c', 'main.c', cddb_corba[0]] + gnet_sources,
	link_with: [libgnomemedia_cddb, libcddb_private],
	include_directories: [top_inc],
	c_args: cddb_cflags,
	dependencies: cddb_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

executable('cddb-track-editor',
	['cddb-disclosure.c', 'cddb-track-editor.c', cddb_corba[0]],
	link_with: [libcddb_slave2, libgnomemedia_cddb],
	include_directories: [top_inc],
	c_args: cddb_cflags,
	dependencies: cddb_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

configure_file(
	input: 'CDDB-Slave2.schemas.in',
	output: 'CDDB-Slave2.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/CDDB-Slave2.schemas',
	skip_if_destdir: true,
)

server_conf = configuration_data()
server_conf.set('LIBEXECDIR', libexecdir)
server_in = configure_file(
	input: 'GNOME_Media_CDDBSlave2.server.in.in',
	output: 'GNOME_Media_CDDBSlave2.server.in',
	configuration: server_conf,
)

custom_target(
	input: server_in,
	output: 'GNOME_Media_CDDBSlave2.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

i18n.merge_file(
	input: 'cddb-slave.desktop.in',
	output: 'cddb-slave.desktop',
	type: 'desktop',
	po_dir: '../po',
	install: true,
	install_dir: datadir / 'applications',
)
