project('gal', 'c',
	version: '2.4.3',
	meson_version: '>= 1.6.0',
	default_options: ['c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
gnome = import('gnome')
i18n = import('i18n')

gal_api_version = '2.4'
gettext_package = 'gal-' + gal_api_version

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
localedir = prefix / get_option('localedir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

gladedir = datadir / ('gal-' + gal_api_version) / meson.project_version() / 'glade'
imagesdir = datadir / ('gal-' + gal_api_version) / meson.project_version() / 'pixmaps/categories'
gal_incdir = 'gal-' + gal_api_version / 'gal'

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
conf.set('ENABLE_NLS', 1)
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOME_EXPLICIT_TRANSLATION_DOMAIN', gettext_package)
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

if cc.has_header('alloca.h')
	conf.set('HAVE_ALLOCA', 1)
endif
if cc.has_function('bind_textdomain_codeset')
	conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
endif
if cc.has_function('dcgettext')
	conf.set('HAVE_DCGETTEXT', 1)
endif
if cc.has_function('gettext')
	conf.set('HAVE_GETTEXT', 1)
endif
if cc.has_function('gnu_get_libc_version')
	conf.set('HAVE_GNU_GET_LIBC_VERSION', 1)
endif
if cc.compiles('#include <locale.h>\nint x = LC_MESSAGES;\n', name: 'LC_MESSAGES')
	conf.set('HAVE_LC_MESSAGES', 1)
endif
if cc.compiles('#include <langinfo.h>\nvoid f(void) { (void) nl_langinfo(CODESET); }\n', name: 'nl_langinfo(CODESET)')
	conf.set('HAVE_CODESET', 1)
endif
if cc.run('''
#include <string.h>
#include <time.h>
int main(void) {
	char buf[16];
	time_t rawtime = 0;
	struct tm *tm = gmtime(&rawtime);
	if (strftime(buf, sizeof(buf), "%l %k", tm) == 0)
		return 1;
	return (strstr(buf, "l") || strstr(buf, "k")) ? 1 : 0;
}
''', name: 'strftime %l and %k').returncode() == 0
	conf.set('HAVE_LKSTRFTIME', 1)
endif

configure_file(output: 'config.h', configuration: conf)

iconv_detect_exe = executable('iconv-detect',
	'iconv-detect.c',
	native: true,
	c_args: ['-Wno-unused-variable'],
)
iconv_detect_h = custom_target('iconv-detect.h',
	output: 'iconv-detect.h',
	command: [
		find_program('python3'), '-c',
		'import os, subprocess, sys; '
		+ 'exe, out = sys.argv[1], sys.argv[2]; '
		+ 'subprocess.run([exe], cwd=os.path.dirname(out), check=True)',
		iconv_detect_exe, '@OUTPUT@',
	],
)

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.2')
atk_dep = dependency('atk')
libgnomecanvas_dep = dependency('libgnomecanvas-2.0', version: '>= 2.2.0.2')
libxml_dep = dependency('libxml-2.0')
libglade_dep = dependency('libglade-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
libgnomeprint_dep = dependency('libgnomeprint-2.2', version: '>= 2.2.0')
libgnomeprintui_dep = dependency('libgnomeprintui-2.2', version: '>= 2.2.1')
x11_dep = dependency('x11')
m_dep = cc.find_library('m', required: false)

gal_deps = [
	glib_dep,
	gobject_dep,
	gtk_dep,
	atk_dep,
	libgnomecanvas_dep,
	libxml_dep,
	libglade_dep,
	libgnome_dep,
	libgnomeui_dep,
	libgnomeprint_dep,
	libgnomeprintui_dep,
	x11_dep,
	m_dep,
]

root_inc = include_directories('.')
gal_inc = include_directories('.', 'gal')

subdir('gal')
subdir('art')
subdir('po')
subdir('tests')

configure_file(
	input: 'gal.pc.in',
	output: 'gal-' + gal_api_version + '.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'GAL_API_VERSION': gal_api_version,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)
