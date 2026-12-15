libspi_headers = [
	'accessible.h',
	'eventlistener.h',
	'action.h',
	'application.h',
	'base.h',
	'component.h',
	'editabletext.h',
	'hyperlink.h',
	'hypertext.h',
	'image.h',
	'devicelistener.h',
	'keystrokelistener.h',
	'keymasks.h',
	'libspi.h',
	'listener.h',
	'relation.h',
	'remoteobject.h',
	'selection.h',
	'stateset.h',
	'streamablecontent.h',
	'table.h',
	'text.h',
	'value.h',
]

install_headers(libspi_headers, subdir: 'at-spi-1.0/libspi')

accessibility_idl = custom_target('Accessibility-idl',
	input: '../idl/Accessibility.idl',
	depend_files: at_spi_idl_files,
	output: [
		'Accessibility.h',
		'Accessibility-common.c',
		'Accessibility-skels.c',
		'Accessibility-stubs.c',
		'Accessibility-imodule.c',
	],
	command: [
		orbit_idl,
		'-D__ACCESSIBILITY_COMPILATION__',
		idl_args,
		'--add-imodule',
		'--output-dir', '@OUTDIR@',
		'@INPUT@',
	],
	install: true,
	install_dir: [includedir / 'at-spi-1.0/libspi', false, false, false, false],
)

accessibility_h = accessibility_idl[0]

libspi_deps = [
	libbonobo_dep,
	bonobo_act_dep,
	orbit_dep,
	atk_dep,
	gtk_dep,
	gail_dep,
	x11_dep,
	xtst_dep,
]

idl_c_args = [
	'-Wno-missing-prototypes',
	'-Wno-missing-declarations',
	'-Wno-unused-variable',
	'-Wno-unused-function',
	'-Wno-sign-compare',
	'-Wno-cast-function-type-mismatch',
]

libspi_idl_lib = static_library('spi-idl',
	[accessibility_idl[0], accessibility_idl[1], accessibility_idl[2], accessibility_idl[3]],
	include_directories: [top_inc],
	dependencies: libspi_deps,
	c_args: idl_c_args,
)

libspi_sources = [
	'accessible.c',
	'action.c',
	'application.c',
	'base.c',
	'component.c',
	'editabletext.c',
	'hyperlink.c',
	'hypertext.c',
	'image.c',
	'devicelistener.c',
	'relation.c',
	'remoteobject.c',
	'selection.c',
	'streamablecontent.c',
	'stateset.c',
	'table.c',
	'text.c',
	'util.c',
	'value.c',
	'listener.c',
	'eventlistener.c',
]

libspi = shared_library('spi',
	libspi_sources,
	accessibility_h,
	link_whole: libspi_idl_lib,
	include_directories: [top_inc],
	dependencies: libspi_deps,
	version: '0.10.6',
	soversion: '0',
	install: true,
	install_rpath: install_rpath,
)

libspi_dep = declare_dependency(
	link_with: libspi,
	include_directories: [top_inc],
	sources: [accessibility_h],
	dependencies: [libbonobo_dep, atk_dep, gtk_dep],
	variables: {'idldir': meson.project_source_root() / 'idl'},
)

meson.override_dependency('libspi-1.0', libspi_dep)

accessibility_mod = shared_module('Accessibility_module',
	[accessibility_idl[0], accessibility_idl[4]],
	name_prefix: '',
	include_directories: [top_inc],
	dependencies: [orbit_dep, libbonobo_dep],
	c_args: idl_c_args,
	install: true,
	install_dir: libdir / 'orbit-2.0',
	install_rpath: install_rpath,
)
