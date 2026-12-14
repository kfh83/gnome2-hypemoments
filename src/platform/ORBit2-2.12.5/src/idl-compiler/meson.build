backends_dir = libdir / 'orbit-2.0/idl-backends'

orbit_idl = executable('orbit-idl-2',
	'orbit-idl-backend.c',
	'orbit-idl-c-backend.c',
	'orbit-idl-c-common.c',
	'orbit-idl-c-deps.c',
	'orbit-idl-c-headers.c',
	'orbit-idl-c-imodule.c',
	'orbit-idl-c-skelimpl.c',
	'orbit-idl-c-skels.c',
	'orbit-idl-c-stubs.c',
	'orbit-idl-c-typecode.c',
	'orbit-idl-c-utils.c',
	'orbit-idl-driver.c',
	'orbit-idl-main.c',
	'orbit-idl-utils.c',
	c_args: ['-DORBIT_BACKENDS_DIR="@0@"'.format(backends_dir), '-DVERSION="@0@"'.format(meson.project_version())],
	include_directories: [root_inc, orbit_inc],
	dependencies: [glib_dep, libidl_dep, popt_dep, m_dep],
	install: true,
	install_rpath: install_rpath,
)
meson.override_find_program('orbit-idl-2', orbit_idl)

install_headers('orbit-idl-backend.h', install_dir: orbit_includedir / 'orbit-idl')
configure_file(
	input: 'ORBit-idl-2.0.pc.in',
	output: 'ORBit-idl-2.0.pc',
	configuration: paths,
	install_dir: libdir / 'pkgconfig',
)
