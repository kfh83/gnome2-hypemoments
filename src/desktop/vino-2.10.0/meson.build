project('vino', 'c',
	version: '2.10.0',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'vino'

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

gtk_dep = dependency('gtk+-2.0', include_type: 'system')
gtk_x11_dep = dependency('gtk+-x11-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
gconf_dep = dependency('gconf-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.5.2')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
x11_dep = dependency('x11', include_type: 'system')
xext_dep = dependency('xext', include_type: 'system')
xdamage_dep = dependency('xdamage', include_type: 'system')
xfixes_dep = dependency('xfixes', include_type: 'system')
xtst_dep = dependency('xtst', include_type: 'system')
zlib_dep = dependency('zlib', include_type: 'system')
jpeg_dep = dependency('libjpeg', include_type: 'system')
gnutls_dep = dependency('gnutls', include_type: 'system')
gcrypt_dep = dependency('libgcrypt', include_type: 'system')

orbit_idl = find_program('orbit-idl-2')
bonobo_activation_idl = bonobo_activation_dep.get_variable('idldir')

vino_server_deps = [
	gtk_x11_dep,
	gconf_dep,
	libglade_dep,
	libgnomeui_dep,
	gnutls_dep,
	gcrypt_dep,
	x11_dep,
	xext_dep,
	xdamage_dep,
	xfixes_dep,
	xtst_dep,
	zlib_dep,
	jpeg_dep,
]

vino_capplet_deps = [
	gtk_dep,
	gconf_dep,
	libglade_dep,
	libgnomeui_dep,
	x11_dep,
]

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'vino')
conf.set_quoted('PACKAGE_NAME', 'vino')
conf.set_quoted('PACKAGE_STRING', 'vino 2.10.0')
conf.set_quoted('PACKAGE_TARNAME', 'vino')
conf.set_quoted('PACKAGE_VERSION', '2.10.0')
conf.set_quoted('VERSION', '2.10.0')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_FCNTL_H', 1)
conf.set('HAVE_GCRYPT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_GETTIMEOFDAY', 1)
conf.set('HAVE_GNUTLS', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LIBJPEG', 1)
conf.set('HAVE_LIBZ', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_NETINET_IN_H', 1)
conf.set('HAVE_STDINT_H', 1)
conf.set('HAVE_STDLIB_H', 1)
conf.set('HAVE_STRING_H', 1)
conf.set('HAVE_SYS_SOCKET_H', 1)
conf.set('HAVE_SYS_STAT_H', 1)
conf.set('HAVE_SYS_TIME_H', 1)
conf.set('HAVE_SYS_TYPES_H', 1)
conf.set('HAVE_UNISTD_H', 1)
conf.set('HAVE_XDAMAGE', 1)
conf.set('HAVE_XSHM', 1)
conf.set('HAVE_XTEST', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

subdir('server')
subdir('capplet')
subdir('icons')
subdir('po')
subdir('tests')
