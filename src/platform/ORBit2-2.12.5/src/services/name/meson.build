services_includedir = orbit_includedir / 'ORBitservices'
services_inc = include_directories('ORBitservices')

subdir('ORBitservices')
install_data('CosNaming.idl', install_dir: datadir / 'idl/orbit-2.0')

libcosnaming = library('ORBitCosNaming-2', cosnaming_h, cosnaming[1], cosnaming[2],
	include_directories: services_inc,
	dependencies: orbit_dep,
	version: '0.0.0',
	install: true,
	install_rpath: install_rpath,
)

# bonobo-activation embeds the name server through this library.
libname_server = static_library('name-server-2',
	'name-support.c',
	'orbit-name-server.c',
	cosnaming_h,
	cosnaming[3],
	include_directories: services_inc,
	dependencies: orbit_dep,
	pic: true,
	install: true,
)

cosnaming_dep = declare_dependency(
	sources: cosnaming_h,
	include_directories: [include_directories('.'), services_inc],
	link_with: libcosnaming,
	dependencies: orbit_dep,
)
executable('name-client-2', 'name-client.c', 'name-support.c', dependencies: cosnaming_dep)
executable('orbit-name-server-2', 'boot.c', link_with: libname_server, dependencies: [cosnaming_dep, popt_dep])

meson.override_dependency('ORBit-CosNaming-2.0', declare_dependency(
	sources: cosnaming_h,
	include_directories: include_directories('.'),
	link_with: libcosnaming,
	dependencies: dependency('ORBit-2.0'),
	version: meson.project_version(),
))
meson.override_dependency('name-server-2', declare_dependency(
	link_with: libname_server,
	dependencies: dependency('ORBit-CosNaming-2.0'),
	version: meson.project_version(),
))
