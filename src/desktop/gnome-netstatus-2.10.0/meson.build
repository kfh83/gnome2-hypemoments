project('gnome-netstatus', 'c',
	version: '2.10.0',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gnome-netstatus'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.3.1', include_type: 'system')
libglade_dep = dependency('libglade-2.0', version: '>= 2.0.0', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.5.2')
libpanelapplet_dep = dependency('libpanelapplet-2.0', version: '>= 2.0.0')

netstatus_deps = [
	libgnomeui_dep,
	libglade_dep,
	libpanelapplet_dep,
	gtk_dep,
]

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'gnome-netstatus')
conf.set_quoted('PACKAGE_NAME', 'gnome-netstatus')
conf.set_quoted('PACKAGE_STRING', 'gnome-netstatus 2.10.0')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-netstatus')
conf.set_quoted('PACKAGE_VERSION', '2.10.0')
conf.set_quoted('VERSION', '2.10.0')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('STDC_HEADERS', 1)
if cc.has_header('sys/sockio.h')
	conf.set('HAVE_SYS_SOCKIO_H', 1)
endif

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

subdir('src')
subdir('icons')
subdir('help')
subdir('po')
subdir('tests')
