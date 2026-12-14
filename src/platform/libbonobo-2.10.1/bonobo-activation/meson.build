activation_includedir = includedir / 'bonobo-activation-2.0/bonobo-activation'

install_headers(
	'bonobo-activation.h',
	'bonobo-activation-activate.h',
	'bonobo-activation-async.h',
	'bonobo-activation-init.h',
	'bonobo-activation-register.h',
	'bonobo-activation-server-info.h',
	'bonobo-activation-shlib.h',
	install_dir: activation_includedir,
)
activation_version = configure_file(
	input: 'bonobo-activation-version.h.in',
	output: 'bonobo-activation-version.h',
	configuration: {
		'BONOBO_MAJOR_VERSION': version[0],
		'BONOBO_MINOR_VERSION': version[1],
		'BONOBO_MICRO_VERSION': version[2],
	},
	install_dir: activation_includedir,
)

# The last two describe the activation server, whose interface is private.
public_interfaces = ['Bonobo_Unknown', 'Bonobo_GenericFactory', 'Bonobo_Activation_types']
activation_headers = [activation_version]
activation_idl_sources = []
foreach idl : activation_idls
	name = fs.stem(idl)
	generated = custom_target(
		input: idl,
		output: [name + '.h', name + '-common.c', name + '-skels.c', name + '-stubs.c'],
		command: [orbit_idl, '--output-dir', '@OUTDIR@', idl_inc, '-D__' + name + '_COMPILATION', '@INPUT@'],
		depend_files: activation_idls,
		install: name in public_interfaces,
		install_dir: [activation_includedir, false, false, false],
	)
	activation_headers += generated[0]
	activation_idl_sources += generated
endforeach

libbonobo_activation = library('bonobo-activation',
	'bonobo-activation-activate.c',
	'bonobo-activation-base-service.c',
	'bonobo-activation-client.c',
	'bonobo-activation-fork-server.c',
	'bonobo-activation-get-language-list.c',
	'bonobo-activation-id.c',
	'bonobo-activation-init.c',
	'bonobo-activation-register.c',
	'bonobo-activation-server-info.c',
	'bonobo-activation-shlib.c',
	activation_idl_sources,
	c_args: '-DG_LOG_DOMAIN="Bonobo-Activation"',
	include_directories: root_inc,
	dependencies: [glib_dep, orbit_dep, cosnaming_dep],
	version: '4.0.0',
	install: true,
	install_rpath: install_rpath,
)
activation_dep = declare_dependency(
	sources: activation_headers,
	include_directories: root_inc,
	link_with: libbonobo_activation,
	dependencies: [glib_dep, orbit_dep],
	version: meson.project_version(),
	variables: {'idldir': meson.project_source_root() / 'idl'},
)
meson.override_dependency('bonobo-activation-2.0', activation_dep)

configure_file(
	input: 'bonobo-activation-2.0.pc.in',
	output: 'bonobo-activation-2.0.pc',
	configuration: paths,
	install_dir: libdir / 'pkgconfig',
)
