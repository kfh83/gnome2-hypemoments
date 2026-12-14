services_includedir = orbit_includedir / 'ORBitservices'

cosnaming = custom_target(
	input: 'CosNaming.idl',
	output: ['CosNaming.h', 'CosNaming-common.c', 'CosNaming-stubs.c', 'CosNaming-skels.c'],
	command: orbit_idl_command + ['@INPUT@', '@OUTPUT@', '--'],
	install: true,
	install_dir: [services_includedir, false, false, false],
)
cosnaming_h = cosnaming[0]
install_headers('CosNaming_impl.h', install_dir: services_includedir)
install_data('CosNaming.idl', install_dir: datadir / 'idl/orbit-2.0')

libcosnaming = library('ORBitCosNaming-2', cosnaming_h, cosnaming[1], cosnaming[2],
	dependencies: orbit_dep,
	version: '0.0.0',
	install: true,
)

# bonobo-activation embeds the name server through this library.
libname_server = static_library('name-server-2',
	'name-support.c',
	'orbit-name-server.c',
	cosnaming_h,
	cosnaming[3],
	dependencies: orbit_dep,
	pic: true,
	install: true,
)

cosnaming_dep = declare_dependency(
	sources: cosnaming_h,
	include_directories: include_directories('.'),
	link_with: libcosnaming,
	dependencies: orbit_dep,
)
executable('name-client-2', 'name-client.c', 'name-support.c', dependencies: cosnaming_dep)
executable('orbit-name-server-2', 'boot.c', link_with: libname_server, dependencies: [cosnaming_dep, popt_dep])

meson.override_dependency('ORBit-CosNaming-2.0', declare_dependency(
	sources: cosnaming_h,
	link_with: libcosnaming,
	dependencies: dependency('ORBit-2.0'),
	version: meson.project_version(),
))
