project('libgail-gnome', 'c',
	version: '1.1.3',
	meson_version: '>= 1.6.0',
	default_options: ['c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')

prefix = get_option('prefix')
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
	'-DVERSION="' + meson.project_version() + '"',
	language: 'c',
)

conf = configuration_data()
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: conf)

atk_dep = dependency('atk', version: '>= 1.7.2')
gtk_dep = dependency('gtk+-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
libbonoboui_dep = dependency('libbonoboui-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
panelapplet_dep = dependency('libpanelapplet-2.0')
libspi_dep = dependency('libspi-1.0')
cspi_dep = dependency('cspi-1.0')

gail_gnome_deps = [
	atk_dep,
	gtk_dep,
	libbonobo_dep,
	libbonoboui_dep,
	libgnomeui_dep,
	panelapplet_dep,
	libspi_dep,
]

top_inc = include_directories('.')

configure_file(
	input: 'libgail-gnome.pc.in',
	output: 'libgail-gnome.pc',
	configuration: {
		'prefix': prefix,
		'exec_prefix': prefix,
		'libdir': libdir,
		'includedir': includedir,
		'VERSION': meson.project_version(),
	},
	install_dir: libdir / 'pkgconfig',
)

subdir('gail-gnome')
subdir('test')
