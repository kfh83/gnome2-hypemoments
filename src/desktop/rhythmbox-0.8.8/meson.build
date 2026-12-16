project('rhythmbox', 'c',
	version: '0.8.8',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
cc = meson.get_compiler('c')

gettext_package = 'rhythmbox'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'rhythmbox'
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
libxml_dep = dependency('libxml-2.0', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
gst_dep = dependency('gstreamer-1.0', include_type: 'system')
gst_pbutils_dep = dependency('gstreamer-pbutils-1.0', include_type: 'system')
gst_tag_dep = dependency('gstreamer-tag-1.0', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0')
orbit_dep = dependency('ORBit-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
libbonoboui_dep = dependency('libbonoboui-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0')

rb_deps = [
	glib_dep,
	gobject_dep,
	gthread_dep,
	gtk_dep,
	libglade_dep,
	libxml_dep,
	x11_dep,
	gst_dep,
	gst_pbutils_dep,
	gst_tag_dep,
	gconf_dep,
	orbit_dep,
	libbonobo_dep,
	libbonoboui_dep,
	bonobo_activation_dep,
	libgnome_dep,
	libgnomeui_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	m_dep,
]

orbit_idl = find_program('orbit-idl-2')
intltool_merge = find_program('intltool-merge')
preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')
python3 = find_program('python3')

libbonobo_idldir = libbonobo_dep.get_variable('idldir')
bonobo_activation_idldir = bonobo_activation_dep.get_variable('idldir')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'rhythmbox')
conf.set_quoted('PACKAGE_BUGREPORT', 'http://bugzilla.gnome.org/enter_bug.cgi?product=rhythmbox')
conf.set_quoted('PACKAGE_NAME', 'rhythmbox')
conf.set_quoted('PACKAGE_STRING', 'rhythmbox 0.8.8')
conf.set_quoted('PACKAGE_TARNAME', 'rhythmbox')
conf.set_quoted('PACKAGE_VERSION', '0.8.8')
conf.set_quoted('VERSION', '0.8.8')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_GTK_2_3', 1)
conf.set('HAVE_GSTREAMER', 1)
conf.set('WITH_RHYTHMDB_TREE', 1)
if cc.has_header('X11/XF86keysym.h')
	conf.set('HAVE_MMKEYS', 1)
endif
if cc.has_function('fwrite_unlocked', prefix: '#define _GNU_SOURCE\n#include <stdio.h>')
	conf.set('HAVE_GNU_FWRITE_UNLOCKED', 1)
endif
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')
po_dir = meson.current_source_dir() / 'po'

common_c_args = [
	'-DGNOMELOCALEDIR="@0@"'.format(localedir),
	'-DSHARE_DIR="@0@"'.format(pkgdatadir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DPIXMAP_DIR="@0@"'.format(datadir / 'pixmaps'),
]

subdir('corba')
subdir('lib')
subdir('metadata')
subdir('player')
subdir('rhythmdb')
subdir('widgets')
subdir('iradio')
subdir('sources')
subdir('shell')
subdir('data')
subdir('help')
subdir('po')
subdir('tests')
