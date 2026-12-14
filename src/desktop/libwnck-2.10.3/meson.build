project('libwnck', 'c',
	version: '2.10.3',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'libwnck'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DG_LOG_DOMAIN="Wnck"',
	'-DSN_API_NOT_YET_FROZEN',
	'-DWNCK_I_KNOW_THIS_IS_UNSTABLE',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
x11_dep = dependency('x11')

config = configuration_data()
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('WNCK_LOCALEDIR', localedir)
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

subdir('libwnck')
subdir('tests')
subdir('po')

install_subdir('doc/html', install_dir: datadir / 'gtk-doc/html/libwnck', strip_directory: true)
