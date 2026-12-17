project('eog', 'c',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'eog'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.4.0', include_type: 'system')
gdk_pixbuf_dep = dependency('gdk-pixbuf-2.0', version: '>= 2.4.0', include_type: 'system')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.5.91', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.5.92', include_type: 'system')
libglade_dep = dependency('libglade-2.0', version: '>= 2.3.6', include_type: 'system')
libart_dep = dependency('libart-2.0', version: '>= 2.3.16', include_type: 'system')
libexif_dep = dependency('libexif', version: '>= 0.5.12')
libjpeg_dep = dependency('libjpeg')
x11_dep = dependency('x11')
popt_dep = cc.find_library('popt')
m_dep = cc.find_library('m', required: false)

eog_deps = [
	gtk_dep,
	gdk_pixbuf_dep,
	gnome_vfs_dep,
	libgnomeui_dep,
	libglade_dep,
	libart_dep,
	libexif_dep,
	libjpeg_dep,
	x11_dep,
	popt_dep,
	m_dep,
]

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('PACKAGE', 'eog')
config.set_quoted('VERSION', meson.project_version())
config.set('HAVE_EXIF', 1)
config.set('HAVE_JPEG', 1)
config.set('HAVE_LIBJPEG', 1)
if cc.has_function('jpeg_simple_progression', dependencies: libjpeg_dep)
	config.set('HAVE_PROGRESSIVE_JPEG', 1)
endif
if cc.has_header('X11/Sunkeysym.h')
	config.set('HAVE_SUNKEYSYM_H', 1)
endif
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

intltool_merge = find_program('intltool-merge')
gconftool = find_program('gconftool-2')
tools_dir = meson.project_source_root() / '../../../tools'

subdir('art')
subdir('jpegutils')
subdir('libeog')
subdir('shell')
subdir('help')
subdir('po')
subdir('tests')

desktop_in = configure_file(
	input: 'eog.desktop.in.in',
	output: 'eog.desktop.in',
	configuration: {'VERSION': meson.project_version()},
)
i18n.merge_file(
	input: desktop_in,
	output: 'eog.desktop',
	type: 'desktop',
	po_dir: meson.current_source_dir() / 'po',
	install: true,
	install_dir: datadir / 'applications',
)

schemas = custom_target(
	'eog.schemas',
	input: 'eog.schemas.in',
	output: 'eog.schemas',
	command: [
		intltool_merge, '--schemas-style', '--utf8', '--quiet',
		'--cache=@PRIVATE_DIR@/cache',
		meson.current_source_dir() / 'po',
		'@INPUT@', '@OUTPUT@',
	],
	env: {'LC_ALL': 'C.UTF-8'},
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

install_data('eog.glade', install_dir: datadir / 'eog/glade')
install_data('gnome-eog.png', install_dir: datadir / 'pixmaps')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	gconftool.full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
