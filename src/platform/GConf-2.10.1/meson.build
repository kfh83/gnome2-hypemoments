project('GConf', 'c',
	version: '2.10.1',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
cc = meson.get_compiler('c')

# Part of the names of the library, its folders and its translations, so that incompatible versions can coexist.
major_version = '2'
gettext_package = 'GConf' + major_version

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
gconf_etcdir = prefix / get_option('sysconfdir') / 'gconf'
gconf_confdir = gconf_etcdir / major_version
backend_dir = libdir / 'GConf' / major_version

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-DGCONF_ENABLE_INTERNALS=1',
	language: 'c',
)
if get_option('trace')
	add_project_arguments('-DGCONF_ENABLE_DEBUG=1', language: 'c')
endif

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gmodule-2.0'),
]
orbit_dep = dependency('ORBit-2.0', version: '>= 2.4.0')
libxml_dep = dependency('libxml-2.0')
popt_dep = dependency('popt')
gtk_dep = dependency('gtk+-2.0', required: get_option('gtk'), include_type: 'system')
orbit_idl = find_program('orbit-idl-2')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('GCONF_LOCALE_DIR', localedir)
config.set_quoted('GCONF_CONFDIR', gconf_confdir)
config.set_quoted('GCONF_ETCDIR', gconf_etcdir)
config.set_quoted('GCONF_BINDIR', bindir)
config.set_quoted('GCONF_SERVERDIR', libexecdir)
config.set_quoted('GCONF_BACKEND_DIR', backend_dir)
config.set_quoted('GCONFD', 'gconfd-' + major_version)
foreach function : ['bind_textdomain_codeset', 'flockfile', 'usleep']
	config.set('HAVE_' + function.to_upper(), cc.has_function(function))
endforeach
configure_file(output: 'config.h', configuration: config)

root_inc = include_directories('.')

subdir('gconf')
subdir('backends')
subdir('po')
subdir('doc')
if gtk_dep.found()
	subdir('examples')
endif
subdir('tests')

configure_file(
	input: 'gconf-2.0.pc.in',
	output: 'gconf-2.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'libexecdir': libexecdir,
		'VERSION': meson.project_version(),
		'MAJOR_VERSION': major_version,
	},
	install_dir: libdir / 'pkgconfig',
)
# The autoconf macro with which other packages install their schemas.
install_data('gconf-2.m4', install_dir: datadir / 'aclocal')
install_emptydir(gconf_etcdir / 'gconf.xml.defaults')
install_emptydir(gconf_etcdir / 'gconf.xml.mandatory')
