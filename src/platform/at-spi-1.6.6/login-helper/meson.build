install_headers('login-helper.h', subdir: 'at-spi-1.0/login-helper')

loginhelper_idl = custom_target('Accessibility_LoginHelper-idl',
	input: '../idl/Accessibility_LoginHelper.idl',
	depend_files: at_spi_idl_files,
	output: [
		'Accessibility_LoginHelper.h',
		'Accessibility_LoginHelper-common.c',
		'Accessibility_LoginHelper-skels.c',
		'Accessibility_LoginHelper-stubs.c',
		'Accessibility_LoginHelper-imodule.c',
	],
	command: [
		orbit_idl,
		idl_args,
		'--add-imodule',
		'--output-dir', '@OUTDIR@',
		'@INPUT@',
	],
	install: true,
	install_dir: [includedir / 'at-spi-1.0/login-helper', false, false, false, false],
)

loginhelper_h = loginhelper_idl[0]

loginhelper_deps = [
	libspi_dep,
	libbonobo_dep,
	orbit_dep,
	atk_dep,
	gtk_dep,
	x11_dep,
]

loginhelper_idl_lib = static_library('loginhelper-idl',
	[loginhelper_idl[0], loginhelper_idl[1], loginhelper_idl[2], loginhelper_idl[3]],
	include_directories: [top_inc],
	dependencies: loginhelper_deps,
	c_args: idl_c_args,
)

libloginhelper = shared_library('loginhelper',
	'login-helper.c',
	loginhelper_h,
	link_whole: loginhelper_idl_lib,
	include_directories: [top_inc],
	dependencies: loginhelper_deps,
	version: '0.0.0',
	soversion: '0',
	install: true,
	install_rpath: install_rpath,
)

libloginhelper_dep = declare_dependency(
	link_with: libloginhelper,
	include_directories: [top_inc],
	sources: [loginhelper_h],
	dependencies: [libbonobo_dep, atk_dep, gtk_dep, libspi_dep],
	variables: {'idldir': meson.project_source_root() / 'idl'},
)

meson.override_dependency('libloginhelper-1.0', libloginhelper_dep)

loginhelper_mod = shared_module('Accessibility_LoginHelper_module',
	[loginhelper_idl[0], loginhelper_idl[4]],
	name_prefix: '',
	include_directories: [top_inc],
	dependencies: [orbit_dep, libbonobo_dep],
	c_args: idl_c_args,
	install: true,
	install_dir: libdir / 'orbit-2.0',
	install_rpath: install_rpath,
)
