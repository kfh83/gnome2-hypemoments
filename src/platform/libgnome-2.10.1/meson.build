project('libgnome', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
python = import('python').find_installation()
cc = meson.get_compiler('c')

gettext_package = 'libgnome-2.0'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
localstatedir = prefix / get_option('localstatedir')
sysconfdir = prefix / get_option('sysconfdir')
serverdir = libdir / 'bonobo/servers'
monikerdir = libdir / 'bonobo/monikers'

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
orbit_dep = dependency('ORBit-2.0')
gconf_dep = dependency('gconf-2.0', version: '>= 1.1.1')
bonobo_dep = dependency('libbonobo-2.0', version: '>= 2.0.0')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.5.3')
popt_dep = dependency('popt')
# Only the place of its modules is used.
gtk_dep = dependency('gtk+-2.0', required: false)
canberra_dep = dependency('libcanberra', required: get_option('sound'))
intltool_merge = find_program('intltool-merge')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set('HAVE_CANBERRA', canberra_dep.found())
config.set('HAVE_SYS_FSUID_H', cc.has_header('sys/fsuid.h'))
foreach function : ['bind_textdomain_codeset', 'clearenv', 'getc_unlocked', 'setfsgid']
	config.set('HAVE_' + function.to_upper(), cc.has_function(function))
endforeach
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('GNOMEVFSVERSION', vfs_dep.version())
config.set_quoted('LIBGNOME_PREFIX', prefix)
config.set_quoted('LIBGNOME_LIBDIR', libdir)
config.set_quoted('LIBGNOME_DATADIR', datadir)
config.set_quoted('LIBGNOME_LOCALEDIR', localedir)
config.set_quoted('LIBGNOME_SYSCONFDIR', sysconfdir)
if gtk_dep.found()
	config.set_quoted('GTK_MODULES_DIR', gtk_dep.get_variable('libdir') / 'gtk-2.0/modules')
endif
configure_file(output: 'config.h', configuration: config)

root_inc = include_directories('.')

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']

subdir('libgnome')
subdir('monikers')
subdir('schemas')
subdir('gnome-data')
subdir('po')
subdir('tests')
install_subdir('doc/reference/html', install_dir: datadir / 'gtk-doc/html/libgnome', strip_directory: true)
