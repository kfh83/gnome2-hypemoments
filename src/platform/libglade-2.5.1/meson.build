project('libglade', 'c',
	version: '2.5.1',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
python = import('python').find_installation()

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gmodule-2.0'),
]
atk_dep = dependency('atk', version: '>= 1.9.0')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
libxml_dep = dependency('libxml-2.0', version: '>= 2.4.10')

config = configuration_data()
config.set('DEBUG', get_option('trace'))
config.set('ENABLE_NLS', true)
config.set('HAVE_GTK_PLUG', cc.has_function('gtk_plug_get_type', dependencies: gtk_dep))
configure_file(output: 'config.h', configuration: config)

root_inc = include_directories('.')

subdir('glade')

libglade_convert = configure_file(
	input: 'libglade-convert.in',
	output: 'libglade-convert',
	configuration: {'PYTHON': python.full_path()},
	install_dir: bindir,
	install_mode: 'rwxr-xr-x',
)
executable('test-libglade', 'test-libglade.c', export_dynamic: true, dependencies: libglade_dep)

subdir('tests')
install_subdir('doc/html', install_dir: datadir / 'gtk-doc/html/libglade', strip_directory: true)

configure_file(
	input: 'libglade-2.0.pc.in',
	output: 'libglade-2.0.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)
install_data('glade-2.0.dtd', 'catalog.xml', install_dir: datadir / 'xml/libglade')
