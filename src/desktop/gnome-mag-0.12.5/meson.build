project('gnome-mag', 'c',
	version: '0.12.5',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

gettext_package = 'gnome-mag'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', version: '>= 1.3.11', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.1.0', include_type: 'system')
gdk_pixbuf_dep = dependency('gdk-pixbuf-2.0', include_type: 'system')
popt_dep = dependency('popt', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
xext_dep = dependency('xext', include_type: 'system')
xdamage_dep = dependency('xdamage', include_type: 'system')
xfixes_dep = dependency('xfixes', include_type: 'system')
m_dep = cc.find_library('m', required: false)

orbit_dep = dependency('ORBit-2.0', version: '>= 2.3.100')
libbonobo_dep = dependency('libbonobo-2.0', version: '>= 1.107.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libloginhelper_dep = dependency('libloginhelper-1.0', version: '>= 1.5.2')

orbit_idl = find_program('orbit-idl-2')
libbonobo_idl = libbonobo_dep.get_variable('idldir')
bonobo_activation_idl = bonobo_activation_dep.get_variable('idldir')
at_spi_idl = libloginhelper_dep.get_variable('idldir')

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'gnome-mag')
conf.set_quoted('PACKAGE_NAME', 'gnome-mag')
conf.set_quoted('PACKAGE_STRING', 'gnome-mag 0.12.5')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-mag')
conf.set_quoted('PACKAGE_VERSION', '0.12.5')
conf.set_quoted('VERSION', '0.12.5')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DAMAGE', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_XFIXES', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

install_data('idl/GNOME_Magnifier.idl', install_dir: datadir / 'idl/gnome-mag-1.0')
install_data('cursors/default-cursor.xpm', install_dir: datadir / 'gnome-mag')
install_subdir('cursors/1_32', install_dir: datadir / 'gnome-mag/1_32', strip_directory: true)

top_inc = include_directories('.')

subdir('magnifier')
subdir('po')
subdir('tests')
