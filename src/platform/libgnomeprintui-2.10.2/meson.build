project('libgnomeprintui', 'c',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
cc = meson.get_compiler('c')
tools_dir = meson.project_source_root() / '../../../tools'

gettext_package = 'libgnomeprintui-2.2'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
pkgconfigdir = libdir / 'pkgconfig'

gpui_inc_dir = includedir / 'libgnomeprintui-2.2/libgnomeprintui'
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0')
libgnomeprint_dep = dependency('libgnomeprint-2.2')
libgnomecanvas_dep = dependency('libgnomecanvas-2.0')
libglade_dep = dependency('libglade-2.0')
popt_dep = dependency('popt')
m_dep = cc.find_library('m', required: false)

gpui_deps = [
	gtk_dep,
	libgnomeprint_dep,
	libgnomecanvas_dep,
	m_dep,
]

python3 = find_program('python3')
with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)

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

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')

subdir('libgnomeprintui')
subdir('po')
subdir('tests')
subdir('examples')

install_subdir('doc/html',
	install_dir: datadir / 'gtk-doc/html/libgnomeprintui',
	strip_directory: true,
)
