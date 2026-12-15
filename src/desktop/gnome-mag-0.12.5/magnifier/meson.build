mag_corba = custom_target('gnome-mag-corba',
	input: '../idl/GNOME_Magnifier.idl',
	output: [
		'GNOME_Magnifier.h',
		'GNOME_Magnifier-common.c',
		'GNOME_Magnifier-skels.c',
		'GNOME_Magnifier-stubs.c',
		'GNOME_Magnifier-imodule.c',
	],
	command: [
		orbit_idl,
		'-I', bonobo_activation_idl,
		'-I', libbonobo_idl,
		'-I', at_spi_idl,
		'-I', meson.project_source_root() / 'idl',
		'--add-imodule',
		'--output-dir=@OUTDIR@',
		'@INPUT@',
	],
	install: true,
	install_dir: [includedir / 'gnome-mag-1.0/magnifier', false, false, false, false],
)

lib_deps = [
	glib_dep,
	orbit_dep,
	libbonobo_dep,
	bonobo_activation_dep,
]

mag_deps = lib_deps + [
	gtk_dep,
	gdk_pixbuf_dep,
	libloginhelper_dep,
	popt_dep,
	x11_dep,
	xext_dep,
	xdamage_dep,
	xfixes_dep,
	m_dep,
]

libgnome_mag = shared_library('gnome-mag',
	[
		mag_corba[0],
		mag_corba[1],
		mag_corba[3],
	],
	include_directories: [top_inc],
	dependencies: lib_deps,
	version: '2.0.5',
	soversion: '2',
	install: true,
	install_rpath: install_rpath,
)

shared_module('GNOME_Magnifier_module',
	[mag_corba[0], mag_corba[4]],
	name_prefix: '',
	include_directories: [top_inc],
	dependencies: lib_deps + [libloginhelper_dep],
	install: true,
	install_dir: libdir / 'orbit-2.0',
	install_rpath: install_rpath,
)

executable('magnifier',
	[
		'magnifier-main.c',
		'magnifier.c',
		'zoom-region.c',
		'damage-client.c',
		mag_corba[0],
		mag_corba[1],
		mag_corba[2],
	],
	link_with: [libgnome_mag],
	include_directories: [top_inc],
	c_args: [
		'-DCURSORSDIR="@0@"'.format(datadir / 'gnome-mag'),
	],
	dependencies: mag_deps,
	install: true,
	install_rpath: install_rpath,
)

server_conf = configuration_data()
server_conf.set('BINDIR', bindir)
server_in = configure_file(
	input: 'GNOME_Magnifier.server.in.in',
	output: 'GNOME_Magnifier.server.in',
	configuration: server_conf,
)

custom_target('gnome-mag-server',
	input: server_in,
	output: 'GNOME_Magnifier.server',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: libdir / 'bonobo/servers',
)

pkgconfig.generate(libgnome_mag,
	filebase: 'gnome-mag-1.0',
	name: 'gnome-mag',
	description: 'Gnome Screen Magnifier',
	subdirs: 'gnome-mag-1.0',
	requires: ['libbonobo-2.0', 'gtk+-2.0'],
	variables: ['idldir=${datadir}/idl/gnome-mag-1.0'],
)

gnome_mag_dep = declare_dependency(
	link_with: libgnome_mag,
	include_directories: [top_inc, include_directories('.')],
	sources: [mag_corba[0]],
	dependencies: lib_deps + [gtk_dep],
	variables: {'idldir': meson.project_source_root() / 'idl'},
)
meson.override_dependency('gnome-mag-1.0', gnome_mag_dep)
