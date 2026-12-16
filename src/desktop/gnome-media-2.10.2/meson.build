project('gnome-media', 'c',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')

gettext_package = 'gnome-media-2.0'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', version: '>= 1.3.7', include_type: 'system')
gthread_dep = dependency('gthread-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.3.1', include_type: 'system')
gail_dep = dependency('gail', version: '>= 0.0.3', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', include_type: 'system')
gst_dep = dependency('gstreamer-1.0', include_type: 'system')
gst_audio_dep = dependency('gstreamer-audio-1.0', include_type: 'system')
gst_video_dep = dependency('gstreamer-video-1.0', include_type: 'system')
gst_pbutils_dep = dependency('gstreamer-pbutils-1.0', include_type: 'system')
pulse_dep = dependency('libpulse', include_type: 'system')
pulse_glib_dep = dependency('libpulse-mainloop-glib', include_type: 'system')
pulse_simple_dep = dependency('libpulse-simple', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0')
orbit_dep = dependency('ORBit-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
libnautilus_burn_dep = dependency('libnautilus-burn', version: '>= 2.9.0')

orbit_idl = find_program('orbit-idl-2')
libbonobo_idl = libbonobo_dep.get_variable('idldir')
bonobo_activation_idl = bonobo_activation_dep.get_variable('idldir')

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')

conf = configuration_data()
conf.set_quoted('DEFAULT_MIXER', 'pulse')
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOMECC_DESKTOP_DIR', datadir / 'applications')
conf.set_quoted('GNOME_MEDIA_VERSION', '2.10.2')
conf.set_quoted('GNOME_MEDIA_VERSION_RELEASE', '2.10.2')
conf.set_quoted('MAIL_TRANSFER_AGENT', '/usr/sbin/sendmail')
conf.set_quoted('PACKAGE', 'gnome-media')
conf.set_quoted('PACKAGE_NAME', 'gnome-media')
conf.set_quoted('PACKAGE_STRING', 'gnome-media 2.10.2')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-media')
conf.set_quoted('PACKAGE_VERSION', '2.10.2')
conf.set_quoted('VERSION', '2.10.2')
conf.set_quoted('default_cd_device', '/dev/cdrom')
conf.set('ENABLE_IPV6', 1)
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BASENAME', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_CDROMCLOSETRAY_IOCTL', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_DLFCN_H', 1)
conf.set('HAVE_FCNTL_H', 1)
conf.set('HAVE_GETPAGESIZE', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LIMITS_H', 1)
conf.set('HAVE_LINUX_CDROM_H', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_MALLOC_H', 1)
conf.set('HAVE_MMAP', 1)
conf.set('HAVE_POLL', 1)
conf.set('HAVE_SYS_IOCTL_H', 1)
conf.set('HAVE_SYS_PARAM_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

ver_conf = configuration_data()
ver_conf.set('PACKAGE', 'gnome-media')
ver_conf.set('VERSION', '2.10.2')
configure_file(input: 'version.h.in', output: 'version.h', configuration: ver_conf)

top_inc = include_directories('.')

subdir('cddb-slave2')
subdir('profiles')
subdir('gnome-cd')
subdir('grecord')
subdir('gst-mixer')
subdir('gstreamer-properties')
subdir('vu-meter')
subdir('po')
subdir('tests')
