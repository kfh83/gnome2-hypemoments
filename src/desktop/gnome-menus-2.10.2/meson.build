project('gnome-menus', 'c',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
sysconfdir = prefix / get_option('sysconfdir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DMENU_I_KNOW_THIS_IS_UNSTABLE',
	# Keeps the messages that MENU_VERBOSE turns on.
	'-DG_ENABLE_DEBUG',
	language: 'c',
)

glib_dep = dependency('glib-2.0', version: '>= 2.68')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.8.2')

config = configuration_data()
config.set_quoted('GETTEXT_PACKAGE', meson.project_name())
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

subdir('libmenu')
subdir('layout')
subdir('desktop-directories')
subdir('util')
subdir('tests')
subdir('po')
