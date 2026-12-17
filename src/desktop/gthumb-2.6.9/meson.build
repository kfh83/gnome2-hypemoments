project('gthumb', 'c',
	version: '2.6.9',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
i18n = import('i18n')
gnome = import('gnome')

gettext_package = 'gthumb'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
mandir = prefix / get_option('mandir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'gthumb'
gladedir = pkgdatadir / 'glade'
moduledir = libdir / 'gthumb/modules'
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
gmodule_dep = dependency('gmodule-2.0', include_type: 'system')
gio_dep = dependency('gio-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', include_type: 'system')
libgnomecanvas_dep = dependency('libgnomecanvas-2.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
xrender_dep = dependency('xrender', include_type: 'system')
libjpeg_dep = dependency('libjpeg', include_type: 'system')
libpng_dep = dependency('libpng', include_type: 'system')
libtiff_dep = dependency('libtiff-4', include_type: 'system')
libexif_dep = dependency('libexif', include_type: 'system')
libgphoto2_dep = dependency('libgphoto2', required: false, include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', include_type: 'system')
gnome_vfs_dep = dependency('gnome-vfs-2.0', include_type: 'system')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0', include_type: 'system')
libgnomeprint_dep = dependency('libgnomeprint-2.2', include_type: 'system')
libgnomeprintui_dep = dependency('libgnomeprintui-2.2', include_type: 'system')

gthumb_deps = [
	glib_dep,
	gobject_dep,
	gthread_dep,
	gmodule_dep,
	gio_dep,
	gtk_dep,
	libgnomecanvas_dep,
	libxml_dep,
	libglade_dep,
	x11_dep,
	xrender_dep,
	libjpeg_dep,
	libpng_dep,
	libtiff_dep,
	libexif_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	libgnomeprint_dep,
	libgnomeprintui_dep,
	m_dep,
]
if libgphoto2_dep.found()
	gthumb_deps += libgphoto2_dep
endif

tools_dir = meson.project_source_root() / '../../../tools'
merge_xml = find_program('merge-xml', 'merge_xml.py', dirs: [tools_dir])
msgfmt = find_program('msgfmt')
preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas', 'install_schemas.py', dirs: [tools_dir])
gconftool = find_program('gconftool-2')
po_dir = meson.current_source_dir() / 'po'

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('LOCALEDIR', localedir)
conf.set_quoted('PACKAGE', 'gthumb')
conf.set_quoted('PACKAGE_NAME', 'gthumb')
conf.set_quoted('PACKAGE_STRING', 'gthumb 2.6.9')
conf.set_quoted('PACKAGE_TARNAME', 'gthumb')
conf.set_quoted('PACKAGE_VERSION', '2.6.9')
conf.set_quoted('VERSION', '2.6.9')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LIBJPEG', 1)
conf.set('HAVE_PROGRESSIVE_JPEG', 1)
conf.set('HAVE_LIBTIFF', 1)
conf.set('HAVE_LIBEXIF', 1)
conf.set('HAVE_RENDER', 1)
if libgphoto2_dep.found()
	conf.set('HAVE_LIBGPHOTO', 1)
endif
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')

subdir('libgthumb')
subdir('src')
subdir('data')
subdir('doc')
subdir('po')
subdir('tests')
