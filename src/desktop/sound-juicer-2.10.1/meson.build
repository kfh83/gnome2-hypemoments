project('sound-juicer', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
i18n = import('i18n')
gnome = import('gnome')

gettext_package = 'sound-juicer'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'sound-juicer'
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', include_type: 'system')
gobject_dep = dependency('gobject-2.0', include_type: 'system')
gthread_dep = dependency('gthread-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
gst_dep = dependency('gstreamer-1.0', include_type: 'system')
gst_pbutils_dep = dependency('gstreamer-pbutils-1.0', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0')
libnautilus_burn_dep = dependency('libnautilus-burn', version: '>= 2.9.0')
gnome_media_profiles_dep = dependency('gnome-media-profiles')

sj_deps = [
	glib_dep,
	gobject_dep,
	gthread_dep,
	gtk_dep,
	libglade_dep,
	gst_dep,
	gst_pbutils_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	libnautilus_burn_dep,
	gnome_media_profiles_dep,
	m_dep,
]

tools_dir = meson.project_source_root() / '../../../tools'
merge_xml = find_program('merge-xml', 'merge_xml.py', dirs: [tools_dir])
msgfmt = find_program('msgfmt')
preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas', 'install_schemas.py', dirs: [tools_dir])
gconftool = find_program('gconftool-2')
po_dir = meson.current_source_dir() / 'po'

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'sound-juicer')
conf.set_quoted('PACKAGE_NAME', 'sound-juicer')
conf.set_quoted('PACKAGE_STRING', 'sound-juicer 2.10.1')
conf.set_quoted('PACKAGE_TARNAME', 'sound-juicer')
conf.set_quoted('PACKAGE_VERSION', '2.10.1')
conf.set_quoted('VERSION', '2.10.1')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')

subdir('src')
subdir('data')
subdir('help')
subdir('po')
subdir('tests')
