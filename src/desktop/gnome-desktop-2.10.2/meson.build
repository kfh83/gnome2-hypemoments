project('gnome-desktop', 'c',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
python = import('python').find_installation()
cc = meson.get_compiler('c')

gettext_package = 'gnome-desktop-2.0'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	language: 'c',
)

common_deps = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system'),
	dependency('libgnomeui-2.0', version: '>= 2.1.0'),
]
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.0.0')
xml_dep = dependency('libxml-2.0', version: '>= 2.4.19', include_type: 'system')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

subdir('libgnome-desktop')
subdir('gnome-about')
subdir('desktop-docs')
subdir('tests')
subdir('po')

install_subdir('pixmaps', install_dir: datadir)
install_man('man/gnome-about.1')
