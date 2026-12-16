project('gnome-volume-manager', 'c',
	version: '1.2.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gnome-volume-manager'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'gnome-volume-manager'
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', include_type: 'system')
gio_dep = dependency('gio-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.6.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')

gconf_dep = dependency('gconf-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.1.5')

install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'gnome-volume-manager')
conf.set_quoted('PACKAGE_NAME', 'gnome-volume-manager')
conf.set_quoted('PACKAGE_STRING', 'gnome-volume-manager 1.2.2')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-volume-manager')
conf.set_quoted('PACKAGE_VERSION', '1.2.2')
conf.set_quoted('VERSION', '1.2.2')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

install_data('gnome-volume-properties.glade', install_dir: pkgdatadir)

i18n.merge_file(
	input: 'gnome-volume-properties.desktop.in',
	output: 'gnome-volume-properties.desktop',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'gnome-volume-manager.schemas.in',
	output: 'gnome-volume-manager.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)
meson.add_install_script(
	install_schemas,
	gconftool.full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gnome-volume-manager.schemas',
	skip_if_destdir: true,
)

top_inc = include_directories('.')

subdir('src')
subdir('po')
subdir('tests')
