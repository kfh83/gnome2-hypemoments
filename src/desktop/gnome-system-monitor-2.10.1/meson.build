project('gnome-system-monitor', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gnome-system-monitor'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.5.0', include_type: 'system')
libgtop_dep = dependency('libgtop-2.0', version: '>= 2.9.5', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', version: '>= 2.0.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.0.0')
gconf_dep = dependency('gconf-2.0', version: '>= 1.1.5')
libwnck_dep = dependency('libwnck-1.0', version: '>= 2.5.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.6.0')

procman_deps = [
	libgnome_dep,
	libgnomeui_dep,
	gconf_dep,
	libgtop_dep,
	libwnck_dep,
	gtk_dep,
	gnome_vfs_dep,
]

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOME_ICONDIR', datadir / 'pixmaps')
conf.set_quoted('PACKAGE', 'gnome-system-monitor')
conf.set_quoted('PACKAGE_LOCALE_DIR', localedir)
conf.set_quoted('PACKAGE_NAME', 'gnome-system-monitor')
conf.set_quoted('PACKAGE_STRING', 'gnome-system-monitor 2.10.1')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-system-monitor')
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

desktop_conf = configuration_data()
desktop_conf.set('VERSION', meson.project_version())
desktop_in = configure_file(
	input: 'gnome-system-monitor.desktop.in.in',
	output: 'gnome-system-monitor.desktop.in',
	configuration: desktop_conf,
)

i18n.merge_file(
	input: desktop_in,
	output: 'gnome-system-monitor.desktop',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: datadir / 'applications',
)

subdir('src')
subdir('help')
subdir('po')
subdir('tests')
