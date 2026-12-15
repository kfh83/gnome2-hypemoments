project('gtkhtml', 'c',
	version: '3.5.7',
	meson_version: '>= 1.6.0',
	default_options: ['c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
gnome = import('gnome')
i18n = import('i18n')
python3 = find_program('python3')

gtkhtml_api_version = '3.6'
editor_api_version = '3.6'
gtkhtml_release_string = 'gtkhtml-' + gtkhtml_api_version
gettext_package = gtkhtml_release_string

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

gtkhtml_datadir = datadir / gtkhtml_release_string
gtkhtml_icondir = gtkhtml_datadir / 'icons'
gtkhtml_incdir = 'libgtkhtml-' + gtkhtml_api_version / 'gtkhtml'
privlibdir = libdir / 'gtkhtml'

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
conf.set('ENABLE_NLS', 1)
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOME_EXPLICIT_TRANSLATION_DOMAIN', gettext_package)
conf.set_quoted('GTKHTML_API_VERSION', gtkhtml_api_version)
conf.set_quoted('EDITOR_API_VERSION', editor_api_version)
conf.set_quoted('GTKHTML_RELEASE_STRING', gtkhtml_release_string)
conf.set('GNOME_GTKHTML_EDITOR_SHLIB', 1)
conf.set('PANGO_1_5_OR_HIGHER', 1)
conf.set('USE_GTKFILECHOOSER', 1)
conf.set('STDC_HEADERS', 1)
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('VERSION', meson.project_version())

foreach hdr : [
	['alloca.h', 'HAVE_ALLOCA_H'],
	['dlfcn.h', 'HAVE_DLFCN_H'],
	['inttypes.h', 'HAVE_INTTYPES_H'],
	['locale.h', 'HAVE_LOCALE_H'],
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

if cc.has_function('bind_textdomain_codeset')
	conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
endif
if cc.has_function('dcgettext')
	conf.set('HAVE_DCGETTEXT', 1)
endif
if cc.has_function('gettext')
	conf.set('HAVE_GETTEXT', 1)
endif
if cc.compiles('#include <locale.h>\nint x = LC_MESSAGES;\n', name: 'LC_MESSAGES')
	conf.set('HAVE_LC_MESSAGES', 1)
endif

configure_file(output: 'config.h', configuration: conf)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.2.0')
gail_dep = dependency('gail', version: '>= 0.13')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 1.112.1')
libgnomeprint_dep = dependency('libgnomeprint-2.2', version: '>= 2.8.0')
libgnomeprintui_dep = dependency('libgnomeprintui-2.2', version: '>= 2.2.1')
libglade_dep = dependency('libglade-2.0', version: '>= 2.0.0')
libbonoboui_dep = dependency('libbonoboui-2.0', version: '>= 2.2.4')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_act_dep = dependency('bonobo-activation-2.0')
orbit_dep = dependency('ORBit-2.0')
fribidi_dep = dependency('fribidi')
m_dep = cc.find_library('m', required: false)

gtkhtml_deps = [
	gtk_dep,
	libgnomeui_dep,
	libgnomeprint_dep,
	libgnomeprintui_dep,
	libglade_dep,
	gail_dep,
	fribidi_dep,
	m_dep,
]

editor_deps = gtkhtml_deps + [
	libbonoboui_dep,
	libbonobo_dep,
	bonobo_act_dep,
	orbit_dep,
]

orbit_idl = find_program('orbit-idl-2')
idl_args = [
	'-I', libbonobo_dep.get_variable('idldir'),
	'-I', bonobo_act_dep.get_variable('idldir'),
]
merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
with_display = find_program('with-display')
in_folder = find_program('in-folder')

top_inc = include_directories('.')
src_inc = include_directories('.', 'src')

subdir('a11y')
subdir('src')
subdir('components')
subdir('art')
subdir('po')
