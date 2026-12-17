project('totem', 'c',
	version: '1.0.5',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

gettext_package = 'totem'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
mandir = prefix / get_option('mandir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', version: '>= 2.6.3', include_type: 'system')
gobject_dep = dependency('gobject-2.0', include_type: 'system')
gthread_dep = dependency('gthread-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.5.6', include_type: 'system')
gtk_x11_dep = dependency('gtk+-x11-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', include_type: 'system')
gst_dep = dependency('gstreamer-1.0', include_type: 'system')
gst_audio_dep = dependency('gstreamer-audio-1.0', include_type: 'system')
gst_video_dep = dependency('gstreamer-video-1.0', include_type: 'system')
gst_tag_dep = dependency('gstreamer-tag-1.0', include_type: 'system')
gst_pbutils_dep = dependency('gstreamer-pbutils-1.0', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
xtst_dep = dependency('xtst', include_type: 'system')
xrandr_dep = dependency('xrandr', include_type: 'system')
xxf86vm_dep = dependency('xxf86vm', include_type: 'system')
xrender_dep = dependency('xrender', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.3.3', include_type: 'system')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.1.6', include_type: 'system')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0', version: '>= 2.1.6', include_type: 'system')
gnome_desktop_dep = dependency('gnome-desktop-2.0', version: '>= 2.1.5', include_type: 'system')
libnautilus_burn_dep = dependency('libnautilus-burn', version: '>= 2.9.0', include_type: 'system')
libnautilus_extension_dep = dependency('libnautilus-extension', include_type: 'system')

preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')
sh = find_program('sh')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'totem')
conf.set_quoted('PACKAGE_BUGREPORT', 'http://bugzilla.gnome.org/enter_bug.cgi?product=totem')
conf.set_quoted('PACKAGE_NAME', 'totem')
conf.set_quoted('PACKAGE_STRING', 'totem 1.0.5')
conf.set_quoted('PACKAGE_TARNAME', 'totem')
conf.set_quoted('PACKAGE_VERSION', '1.0.5')
conf.set_quoted('VERSION', '1.0.5')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_DLFCN_H', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_INTTYPES_H', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_MEMORY_H', 1)
conf.set('HAVE_NAUTILUS', 1)
conf.set('HAVE_NCB', 1)
conf.set('HAVE_STDINT_H', 1)
conf.set('HAVE_STDLIB_H', 1)
conf.set('HAVE_STRINGS_H', 1)
conf.set('HAVE_STRING_H', 1)
conf.set('HAVE_SYS_STAT_H', 1)
conf.set('HAVE_SYS_TYPES_H', 1)
conf.set('HAVE_UNISTD_H', 1)
conf.set('HAVE_XFREE', 1)
conf.set('HAVE_XTEST', 1)
conf.set('HAVE_XVIDMODE', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')

subdir('data')
subdir('src')
subdir('help')
subdir('po')
subdir('tests')
