project('dasher', 'c', 'cpp',
	version: '3.2.18',
	meson_version: '>= 1.3.0',
	default_options: [
		'buildtype=debugoptimized',
		'c_std=gnu17',
		'cpp_std=gnu++14',
		'warning_level=2',
		'werror=true',
	],
)

i18n = import('i18n')
cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')

gettext_package = 'dasher'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
mandir = prefix / get_option('mandir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'dasher'
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

add_project_arguments(
	cxx.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'cpp',
)

glib_dep = dependency('glib-2.0', include_type: 'system')
gthread_dep = dependency('gthread-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
expat_dep = dependency('expat', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
xtst_dep = dependency('xtst', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0')
orbit_dep = dependency('ORBit-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
cspi_dep = dependency('cspi-1.0')
gnome_speech_dep = dependency('gnome-speech-1.0')
libwnck_dep = dependency('libwnck-1.0')

dasher_deps = [
	glib_dep,
	gthread_dep,
	gtk_dep,
	libglade_dep,
	expat_dep,
	x11_dep,
	xtst_dep,
	gconf_dep,
	orbit_dep,
	libbonobo_dep,
	bonobo_activation_dep,
	libgnome_dep,
	libgnomeui_dep,
	gnome_vfs_dep,
	cspi_dep,
	gnome_speech_dep,
	libwnck_dep,
	m_dep,
]

preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')
sed = find_program('sed')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'dasher')
conf.set_quoted('PACKAGE_BUGREPORT', 'dasher@mrao.cam.ac.uk')
conf.set_quoted('PACKAGE_NAME', 'dasher')
conf.set_quoted('PACKAGE_STRING', 'dasher 3.2.18')
conf.set_quoted('PACKAGE_TARNAME', 'dasher')
conf.set_quoted('PACKAGE_VERSION', '3.2.18')
conf.set_quoted('VERSION', '3.2.18')
conf.set('ENABLE_NLS', 1)
conf.set('GNOME_A11Y', 1)
conf.set('GNOME_LIBS', 1)
conf.set('GNOME_SPEECH', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_XTST', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

dasher_man = custom_target('dasher-1',
	input: 'Doc/dasher.1.in',
	output: 'dasher.1',
	command: [sed, 's/PACKAGE_VERSION/@0@/'.format(meson.project_version()), '@INPUT@'],
	capture: true,
	install: true,
	install_dir: mandir / 'man1',
)

top_inc = include_directories('.')

subdir('Src')
subdir('Data')
subdir('po')
subdir('tests')
