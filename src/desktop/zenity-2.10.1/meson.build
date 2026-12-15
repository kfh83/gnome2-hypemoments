project('zenity', 'c',
	version: '2.10.1',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'zenity-0.1'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.3.1', include_type: 'system')
glib_dep = dependency('glib-2.0', version: '>= 2.5.3', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
libgnomecanvas_dep = dependency('libgnomecanvas-2.0')
x11_dep = dependency('x11', include_type: 'system')

zenity_deps = [
	gtk_dep,
	glib_dep,
	libglade_dep,
	libgnomecanvas_dep,
	x11_dep,
]

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOME_ICONDIR', datadir / 'pixmaps')
conf.set_quoted('PACKAGE', 'zenity')
conf.set_quoted('PACKAGE_NAME', 'zenity')
conf.set_quoted('PACKAGE_STRING', 'zenity 2.10.1')
conf.set_quoted('PACKAGE_TARNAME', 'zenity')
conf.set_quoted('PACKAGE_VERSION', '2.10.1')
conf.set_quoted('VERSION', '2.10.1')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

subdir('src')
subdir('data')
subdir('help')
subdir('po')
subdir('tests')
