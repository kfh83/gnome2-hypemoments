project('nautilus-open-terminal', 'c',
	version: '0.8',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'nautilus-open-terminal'

prefix = get_option('prefix')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
extensiondir = libdir / 'nautilus/extensions-1.0'
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
]
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
gconf_dep = dependency('gconf-2.0', version: '>= 1.1.9')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.10')
gnome_desktop_dep = dependency('gnome-desktop-2.0', version: '>= 2.9.91')
nautilus_ext_dep = dependency('libnautilus-extension', version: '>= 2.10')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

tools_dir = meson.project_source_root() / '../../../tools'
with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)

subdir('src')
subdir('po')
subdir('tests')
