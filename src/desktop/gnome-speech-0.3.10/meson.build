project('gnome-speech', 'c',
	version: '0.3.10',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', include_type: 'system')
gobject_dep = dependency('gobject-2.0', include_type: 'system')
orbit_dep = dependency('ORBit-2.0', version: '>= 2.3.94')
libbonobo_dep = dependency('libbonobo-2.0', version: '>= 1.97.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0', version: '>= 0.9.1')

orbit_idl = find_program('orbit-idl-2')
libbonobo_idl = libbonobo_dep.get_variable('idldir')
bonobo_activation_idl = bonobo_activation_dep.get_variable('idldir')

gnome_speech_deps = [
	glib_dep,
	gobject_dep,
	orbit_dep,
	libbonobo_dep,
	bonobo_activation_dep,
]

conf = configuration_data()
conf.set_quoted('PACKAGE', 'gnome-speech')
conf.set_quoted('PACKAGE_NAME', 'gnome-speech')
conf.set_quoted('PACKAGE_STRING', 'gnome-speech 0.3.10')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-speech')
conf.set_quoted('PACKAGE_VERSION', '0.3.10')
conf.set_quoted('VERSION', '0.3.10')
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

install_data(
	'idl/GNOME_Speech.idl',
	'idl/GNOME_Speech_Speaker.idl',
	'idl/GNOME_Speech_SpeechCallback.idl',
	'idl/GNOME_Speech_SynthesisDriver.idl',
	install_dir: datadir / 'idl/gnome-speech-1.0',
)

top_inc = include_directories('.')

subdir('gnome-speech')
subdir('drivers/festival')
subdir('tests')
