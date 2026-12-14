project('libgnomeui', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
python = import('python').find_installation()
cc = meson.get_compiler('c')

gettext_package = 'libgnomeui-2.0'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
localstatedir = prefix / get_option('localstatedir')
sysconfdir = prefix / get_option('sysconfdir')

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

common_deps = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gmodule-2.0'),
	dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system'),
	dependency('libgnomecanvas-2.0', version: '>= 2.30', include_type: 'system'),
	dependency('gconf-2.0', version: '>= 1.1.11'),
	dependency('libgnome-2.0', version: '>= 2.0.0'),
	dependency('libbonoboui-2.0', version: '>= 2.0.0'),
]
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.7.3')
keyring_dep = dependency('gnome-keyring-1')
sm_deps = [dependency('sm'), dependency('ice'), dependency('x11')]
jpeg_dep = dependency('libjpeg')
popt_dep = dependency('popt')
libglade_dep = dependency('libglade-2.0', version: '>= 2.0.0')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set('HAVE_GTK_MULTIHEAD', true)
config.set('HAVE_LIBJPEG', true)
config.set('HAVE_LIBSM', true)
config.set('HAVE_LOCALE_H', true)
config.set('HAVE_SETENV', true)
config.set('HAVE_BIND_TEXTDOMAIN_CODESET', cc.has_function('bind_textdomain_codeset'))
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMEUILOCALEDIR', localedir)
config.set_quoted('VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: config)

root_inc = include_directories('.')

subdir('libgnomeui')
subdir('glade')
subdir('images')
subdir('demos')
subdir('test-gnome')
subdir('tests')
subdir('po')
install_subdir('doc/reference/html', install_dir: datadir / 'gtk-doc/html/libgnomeui', strip_directory: true)
