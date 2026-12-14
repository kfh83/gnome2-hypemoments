project('libbonoboui', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
python = import('python').find_installation()
cc = meson.get_compiler('c')

gettext_package = 'libbonoboui-2.0'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
localedir = prefix / get_option('localedir')
localstatedir = prefix / get_option('localstatedir')
serverdir = libdir / 'bonobo/servers'
samplesdir = libdir / 'bonobo-2.0/samples'
uidir = datadir / 'gnome-2.0/ui'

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
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
canvas_dep = dependency('libgnomecanvas-2.0', version: '>= 2.30', include_type: 'system')
x11_dep = dependency('x11')
libxml_dep = dependency('libxml-2.0', version: '>= 2.4.20')
orbit_dep = dependency('ORBit-2.0')
gconf_dep = dependency('gconf-2.0', version: '>= 1.1.9')
bonobo_dep = dependency('libbonobo-2.0', version: '>= 2.3.3')
libgnome_dep = dependency('libgnome-2.0', version: '>= 2.0.0')
popt_dep = dependency('popt')
libglade_dep = dependency('libglade-2.0', version: '>= 2.0.0')
intltool_merge = find_program('intltool-merge')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('PREFIX', prefix)
config.set_quoted('BONOBO_BINDIR', bindir)
config.set_quoted('BONOBO_DATADIR', datadir)
config.set_quoted('BONOBO_LIBDIR', libdir)
config.set_quoted('BONOBO_LOCALEDIR', localedir)
config.set_quoted('BONOBO_LOCALSTATEDIR', localstatedir)
config.set_quoted('BONOBO_PIXMAPDIR', datadir / 'pixmaps')
config.set_quoted('BONOBO_UIDIR', uidir + '/')
config.set_quoted('GNOMELOCALEDIR', localedir)
# Every file that prints the trace tests this value.
config.set10('DEBUG_UI', get_option('trace'))
configure_file(output: 'config.h', configuration: config)

root_inc = include_directories('.')

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']

subdir('bonobo')
subdir('glade')
subdir('samples')
subdir('tools/browser')
subdir('po')
subdir('tests')

install_headers('bonobo.h', 'libbonoboui.h', install_dir: includedir / 'libbonoboui-2.0')
install_subdir('doc/api/html', install_dir: datadir / 'gtk-doc/html/libbonoboui', strip_directory: true)
