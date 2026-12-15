project('gtksourceview', 'c',
	version: '1.2.1',
	meson_version: '>= 1.6.0',
	default_options: ['c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
gnome = import('gnome')
i18n = import('i18n')

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
localedir = prefix / get_option('localedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

gettext_package = 'gtksourceview-1.0'

add_project_arguments(
	cc.get_supported_arguments([
		'-Wmissing-declarations',
		'-Wmissing-prototypes',
		'-Wno-unused-parameter',
		'-fno-strict-aliasing',
	]),
	'-DHAVE_CONFIG_H',
	language: 'c',
)

conf = configuration_data()
conf.set('STDC_HEADERS', 1)
conf.set('ENABLE_NLS', 1)
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOMELOCALEDIR', localedir)
conf.set_quoted('LOCALEDIR', localedir)
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('PACKAGE_NAME', meson.project_name())
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
conf.set_quoted('VERSION', meson.project_version())

foreach hdr : [
	['stdlib.h', 'HAVE_STDLIB_H'],
	['string.h', 'HAVE_STRING_H'],
]
	if cc.has_header(hdr[0])
		conf.set(hdr[1], 1)
	endif
endforeach

if cc.has_function('memset')
	conf.set('HAVE_MEMSET', 1)
endif

have_gnu_regex = true
foreach fn : ['re_compile_pattern', 're_compile_fastmap', 're_search', 're_match']
	if not cc.has_function(fn, prefix: '#define _GNU_SOURCE\n#include <regex.h>')
		have_gnu_regex = false
	endif
endforeach
if have_gnu_regex
	conf.set('NATIVE_GNU_REGEX', 1)
endif

configure_file(output: 'config.h', configuration: conf)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.4.0')
xml_dep = dependency('libxml-2.0', version: '>= 2.5.0')
gnomeprint_dep = dependency('libgnomeprint-2.2', version: '>= 2.7.0')
gnomeprintui_dep = dependency('libgnomeprintui-2.2', version: '>= 2.7.0')
gnomevfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.2.0')

gsv_deps = [
	gtk_dep,
	xml_dep,
	gnomeprint_dep,
]

top_inc = include_directories('.')

configure_file(
	input: 'gtksourceview-1.0.pc.in',
	output: 'gtksourceview-1.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'PACKAGE_NAME': meson.project_name(),
		'PACKAGE_VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

subdir('gtksourceview')
subdir('po')
subdir('docs')
subdir('tests')
