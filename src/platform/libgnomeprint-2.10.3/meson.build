project('libgnomeprint', 'c',
	version: '2.10.3',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
cc = meson.get_compiler('c')
tools_dir = meson.project_source_root() / '../../../tools'

gettext_package = 'libgnomeprint-2.2'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
pkgconfigdir = libdir / 'pkgconfig'

gp_data_dir = datadir / 'libgnomeprint' / meson.project_version()
gp_modules_dir = libdir / 'libgnomeprint' / meson.project_version() / 'modules'
gp_inc_dir = includedir / 'libgnomeprint-2.2/libgnomeprint'
gp_private_inc_dir = gp_inc_dir / 'private'

install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	language: 'c',
)

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gmodule_dep = dependency('gmodule-2.0')
libart_dep = dependency('libart-2.0')
pango_dep = dependency('pango')
pangoft2_dep = dependency('pangoft2')
libxml_dep = dependency('libxml-2.0')
fontconfig_dep = dependency('fontconfig')
freetype_dep = dependency('freetype2')
zlib_dep = dependency('zlib')
cups_dep = dependency('cups')
popt_dep = dependency('popt')
m_dep = cc.find_library('m', required: false)

gp_deps = [
	glib_dep,
	gobject_dep,
	gmodule_dep,
	libart_dep,
	pango_dep,
	pangoft2_dep,
	libxml_dep,
	fontconfig_dep,
	freetype_dep,
	zlib_dep,
	m_dep,
]

merge_xml = find_program('merge-xml', 'merge_xml.py', dirs: tools_dir)
msgfmt = find_program('msgfmt')
in_folder = find_program('in-folder', 'in_folder.py', dirs: tools_dir)
python3 = find_program('python3')

po_dir = meson.current_source_dir() / 'po'
po_files = []
foreach lang : import('fs').read('po/LINGUAS').strip().split('\n')
	po_files += files('po' / lang + '.po')
endforeach

conf = configuration_data()
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('VERSION', meson.project_version())
conf.set('WE_ARE_LIBGNOMEPRINT_INTERNALS', 1)
if cc.has_header('unistd.h')
	conf.set('HAVE_UNISTD_H', 1)
endif
if cc.has_function('mmap')
	conf.set('HAVE_MMAP', 1)
endif
conf.set('HAVE_LC_MESSAGES', 1)
if cc.has_function('popen')
	conf.set('HAVE_POPEN', 1)
endif
if cc.has_function('pclose')
	conf.set('HAVE_PCLOSE', 1)
endif
conf.set('HAVE_ZLIB', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')

subdir('libgnomeprint')
subdir('data')
subdir('po')
subdir('tests')

install_subdir('doc/reference/html',
	install_dir: datadir / 'gtk-doc/html/libgnomeprint',
	strip_directory: true,
)
