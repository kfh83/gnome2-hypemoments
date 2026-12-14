project('gnome-keyring', 'c',
	version: '0.4.9',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')

prefix = get_option('prefix')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	language: 'c',
)

gio_dep = dependency('gio-2.0', version: '>= 2.68')
# The interface that names items by their place on the bus is the part that libsecret calls unstable.
secret_dep = dependency('libsecret-unstable', version: '>= 0.20')

install_headers('gnome-keyring.h', subdir: 'gnome-keyring-1')

libgnome_keyring = shared_library('gnome-keyring',
	'gnome-keyring.c',
	'gnome-keyring-attributes.c',
	'gnome-keyring-items.c',
	'gnome-keyring-network.c',
	'gnome-keyring-operation.c',
	'gnome-keyring-service.c',
	'gnome-keyring-utils.c',
	c_args: ['-DG_LOG_DOMAIN="GnomeKeyring"', '-DSECRET_API_SUBJECT_TO_CHANGE'],
	dependencies: [gio_dep, secret_dep],
	link_args: '-Wl,--version-script=' + meson.current_source_dir() / 'gnome-keyring.map',
	link_depends: files('gnome-keyring.map'),
	version: '0.0.1',
	install: true,
)
gnome_keyring_dep = declare_dependency(
	include_directories: include_directories('.'),
	link_with: libgnome_keyring,
	dependencies: dependency('glib-2.0'),
	version: meson.project_version(),
)
meson.override_dependency('gnome-keyring-1', gnome_keyring_dep)

configure_file(
	input: 'gnome-keyring-1.pc.in',
	output: 'gnome-keyring-1.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

subdir('tests')
