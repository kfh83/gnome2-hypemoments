project('gucharmap', 'c',
	version: '1.4.4',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
localedir = prefix / get_option('localedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.2.0', include_type: 'system')
gobject_dep = dependency('gobject-2.0', version: '>= 2.3.0', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', version: '>= 2.2.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.2.0')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', 'gucharmap')
conf.set_quoted('PACKAGE', 'gucharmap')
conf.set_quoted('PACKAGE_NAME', 'gucharmap')
conf.set_quoted('PACKAGE_STRING', 'gucharmap 1.4.4')
conf.set_quoted('PACKAGE_TARNAME', 'gucharmap')
conf.set_quoted('PACKAGE_VERSION', '1.4.4')
conf.set_quoted('PACKAGE_BUGREPORT', '')
conf.set_quoted('VERSION', '1.4.4')
conf.set('ENABLE_NLS', 1)
conf.set('ENABLE_UNIHAN', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_GNOME', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)
conf.set('UNICHAR_MAX', '0x0010ffff')

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

i18n.merge_file(
	input: 'gucharmap.desktop.in',
	output: 'gucharmap.desktop',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: datadir / 'applications',
)

subdir('gucharmap')
subdir('pixmaps')
subdir('help')
subdir('po')
subdir('tests')
