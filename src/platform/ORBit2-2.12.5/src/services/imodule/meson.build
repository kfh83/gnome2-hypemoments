libimodule = library('ORBit-imodule-2',
	'orbit-imodule-libidl-utils.c',
	'orbit-imodule-utils.c',
	'orbit-imodule.c',
	dependencies: [orbit_dep, libidl_dep],
	version: '0.0.0',
	install: true,
	install_rpath: install_rpath,
)
install_headers('orbit-imodule.h', install_dir: orbit_includedir / 'ORBitservices')

imodule_dep = declare_dependency(
	include_directories: include_directories('.'),
	link_with: libimodule,
	dependencies: [orbit_dep, libidl_dep],
)
meson.override_dependency('ORBit-imodule-2.0', declare_dependency(
	include_directories: include_directories('.'),
	link_with: libimodule,
	dependencies: [dependency('ORBit-2.0'), libidl_dep],
	version: meson.project_version(),
))
