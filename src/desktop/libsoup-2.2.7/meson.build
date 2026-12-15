project('libsoup', 'c',
	version: '2.2.7',
	meson_version: '>= 1.6.0',
	default_options: ['c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
gnome = import('gnome')

soup_api_version = '2.2'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments([
		'-Wmissing-declarations',
		'-Wmissing-prototypes',
		'-Wno-unused-parameter',
		'-fno-strict-aliasing',
	]),
	'-DHAVE_CONFIG_H',
	'-D_REENTRANT',
	language: 'c',
)

conf = configuration_data()
conf.set('STDC_HEADERS', 1)
conf.set('HAVE_SSL', 1)
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('PACKAGE_NAME', meson.project_name())
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
conf.set_quoted('PACKAGE_STRING', meson.project_name() + ' ' + meson.project_version())
conf.set_quoted('VERSION', meson.project_version())

foreach hdr : [
	['alloca.h', 'HAVE_ALLOCA_H'],
	['dlfcn.h', 'HAVE_DLFCN_H'],
	['inttypes.h', 'HAVE_INTTYPES_H'],
	['memory.h', 'HAVE_MEMORY_H'],
	['stdint.h', 'HAVE_STDINT_H'],
	['stdlib.h', 'HAVE_STDLIB_H'],
	['strings.h', 'HAVE_STRINGS_H'],
	['string.h', 'HAVE_STRING_H'],
	['sys/stat.h', 'HAVE_SYS_STAT_H'],
	['sys/types.h', 'HAVE_SYS_TYPES_H'],
	['unistd.h', 'HAVE_UNISTD_H'],
]
	if cc.has_header(hdr[0])
		conf.set(hdr[1], 1)
	endif
endforeach

foreach fn : [
	['gmtime_r', 'HAVE_GMTIME_R'],
	['inet_pton', 'HAVE_INET_PTON'],
	['inet_ntop', 'HAVE_INET_NTOP'],
	['inet_aton', 'HAVE_INET_ATON'],
	['getaddrinfo', 'HAVE_GETADDRINFO'],
	['getnameinfo', 'HAVE_GETNAMEINFO'],
]
	if cc.has_function(fn[0])
		conf.set(fn[1], 1)
	endif
endforeach

if cc.compiles('#include <netinet/in.h>\nstruct sockaddr_in6 s;\n', name: 'IPv6')
	conf.set('HAVE_IPV6', 1)
endif

configure_file(output: 'config.h', configuration: conf)

glib_dep = dependency('glib-2.0', version: '>= 2.4.0')
gobject_dep = dependency('gobject-2.0', version: '>= 2.4.0')
gthread_dep = dependency('gthread-2.0', version: '>= 2.4.0')
xml_dep = dependency('libxml-2.0')
gnutls_dep = dependency('gnutls', version: '>= 3.5.0')

soup_deps = [
	glib_dep,
	gobject_dep,
	gthread_dep,
	xml_dep,
	gnutls_dep,
]

top_inc = include_directories('.')

configure_file(
	input: 'libsoup.pc.in',
	output: 'libsoup-' + soup_api_version + '.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'SOUP_API_VERSION': soup_api_version,
		'VERSION': meson.project_version(),
		'LIBGNUTLS_LIBS': '',
		'XML_LIBS': '',
		'XML_CFLAGS': '',
	},
	install_dir: libdir / 'pkgconfig',
)

subdir('libsoup')
subdir('tests')
subdir('docs')
