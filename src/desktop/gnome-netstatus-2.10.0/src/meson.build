netstatus_enums = gnome.mkenums_simple('netstatus-enums',
	sources: ['netstatus-util.h'],
	identifier_prefix: 'Netstatus',
	symbol_prefix: 'netstatus',
)

netstatus_resources = gnome.compile_resources('netstatus-resources',
	'netstatus-icons.gresource.xml',
	source_dir: ['../icons'],
)

netstatus_cflags = [
	'-DPREFIX="@0@"'.format(prefix),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBDIR="@0@"'.format(libdir),
	'-DNETSTATUS_ICONDIR="@0@"'.format(datadir / 'icons/gnome-netstatus'),
	'-DNETSTATUS_GLADEDIR="@0@"'.format(datadir / 'gnome-netstatus'),
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
]

libnetstatus_core = static_library('netstatus-core',
	[
		'netstatus-util.c',
		'netstatus-iface.c',
		'netstatus-sysdeps.c',
		'netstatus-icon.c',
		'netstatus-dialog.c',
		netstatus_enums,
	],
	include_directories: [top_inc],
	c_args: netstatus_cflags,
	dependencies: netstatus_deps,
)

executable('gnome-netstatus-applet',
	['netstatus-applet.c', netstatus_enums[1], netstatus_resources],
	link_with: libnetstatus_core,
	include_directories: [top_inc],
	c_args: netstatus_cflags,
	dependencies: netstatus_deps,
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

install_data('gnome-netstatus.glade', install_dir: datadir / 'gnome-netstatus')
install_data('GNOME_NetstatusApplet.xml', install_dir: datadir / 'gnome-2.0/ui')

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')

server_conf = configuration_data()
server_conf.set('LIBEXECDIR', libexecdir)
server_in = configure_file(
	input: 'GNOME_NetstatusApplet_Factory.server.in.in',
	output: 'GNOME_NetstatusApplet_Factory.server.in',
	configuration: server_conf,
)

custom_target(
	input: server_in,
	output: 'GNOME_NetstatusApplet_Factory.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

custom_target(
	input: 'netstatus.schemas.in',
	output: 'netstatus.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	find_program('install-schemas'),
	find_program('gconftool-2').full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/netstatus.schemas',
	skip_if_destdir: true,
)
