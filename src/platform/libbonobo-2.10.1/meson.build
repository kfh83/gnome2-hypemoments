project('libbonobo', 'c',
	version: '2.10.1',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

fs = import('fs')
gnome = import('gnome')
i18n = import('i18n')
python = import('python').find_installation()
cc = meson.get_compiler('c')

gettext_package = 'libbonobo-2.0'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
# Each component describes itself in a .server file here.
serverdir = libdir / 'bonobo/servers'
monikerdir = libdir / 'bonobo/monikers'
samplesdir = libdir / 'bonobo-2.0/samples'

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gmodule-2.0'),
]
orbit_dep = dependency('ORBit-2.0', version: '>= 2.9.2')
cosnaming_dep = dependency('ORBit-CosNaming-2.0', version: '>= 2.9.2')
# ORBit2 installs its embeddable name server without a pkg-config file.
name_server_dep = dependency('name-server-2', required: false)
if not name_server_dep.found()
	name_server_dep = cc.find_library('name-server-2')
endif
libxml_dep = dependency('libxml-2.0', version: '>= 2.4.20')
popt_dep = dependency('popt')
dl_dep = dependency('dl')
orbit_idl = find_program('orbit-idl-2')
intltool_merge = find_program('intltool-merge')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set('HAVE_GTHREADS', true)
config.set('BONOBO_ACTIVATION_DEBUG', get_option('activation_trace'))
config.set('G_ENABLE_DEBUG', get_option('trace'))
config.set('HAVE_DLADDR', cc.has_function('dladdr', dependencies: dl_dep, prefix: '#define _GNU_SOURCE\n#include <dlfcn.h>'))
foreach function : ['bind_textdomain_codeset', 'nanosleep', 'setsid', 'sigaction', 'usleep']
	config.set('HAVE_' + function.to_upper(), cc.has_function(function))
endforeach
foreach header : ['syslog.h', 'sys/wait.h']
	config.set('HAVE_' + header.underscorify().to_upper(), cc.has_header(header))
endforeach
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('PREFIX', prefix)
config.set_quoted('BONOBO_ACTIVATION_LOCALEDIR', localedir)
config.set_quoted('BONOBO_BINDIR', bindir)
config.set_quoted('BONOBO_DATADIR', datadir)
config.set_quoted('BONOBO_LIBDIR', libdir)
config.set_quoted('BONOBO_LOCALEDIR', localedir)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('SERVER_CONFDIR', sysconfdir)
config.set_quoted('SERVER_LIBEXECDIR', libexecdir)
config.set_quoted('SERVER_LOCALEDIR', localedir)
config.set_quoted('SERVERINFODIR', serverdir)
configure_file(output: 'config.h', configuration: config)

version = meson.project_version().split('.')
root_inc = include_directories('.')

paths = {
	'prefix': prefix,
	'exec_prefix': prefix,
	'bindir': bindir,
	'datarootdir': datadir,
	'datadir': datadir,
	'includedir': includedir,
	'libdir': libdir,
	'libexecdir': libexecdir,
	'monikerdir': monikerdir,
	'samplesdir': samplesdir,
	'serverdir': serverdir,
	'VERSION': meson.project_version(),
}

# Adds the translations to a .server file.
merge_server = [intltool_merge, '--ba-style', '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']

subdir('idl')
subdir('bonobo-activation')
subdir('bonobo')
subdir('activation-server')
subdir('monikers')
subdir('utils')
subdir('samples/echo')
subdir('tests')
subdir('po')
subdir('doc')

install_headers('libbonobo.h', install_dir: includedir / 'libbonobo-2.0')
# An administrator edits this file, so a new installation leaves an existing one alone.
meson.add_install_script('sh', '-c',
	'test -e "$DESTDIR$2/${1##*/}" || install -D -m 644 -t "$DESTDIR$2" "$1"', 'sh',
	files('bonobo-activation-config.xml'), sysconfdir / 'bonobo-activation',
)
