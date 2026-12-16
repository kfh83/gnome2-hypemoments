project('gnome-games', 'c', 'cpp',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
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

gettext_package = 'gnome-games'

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
	'-DNO_HOWL',
	'-DNO_ESD',
	language: 'c',
)

add_project_arguments(
	cxx.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	'-DNO_HOWL',
	'-DNO_ESD',
	language: 'cpp',
)

glib_dep = dependency('glib-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.5.4', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
librsvg_dep = dependency('librsvg-2.0', version: '>= 2.0', include_type: 'system')
cairo_dep = dependency('cairo', include_type: 'system')
libxml_dep = dependency('libxml-2.0', include_type: 'system')
guile_dep = dependency('guile-3.0', include_type: 'system')
zlib_dep = dependency('zlib', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
m_dep = cc.find_library('m', required: false)

gconf_dep = dependency('gconf-2.0', version: '>= 2.0')
libgnome_dep = dependency('libgnome-2.0', version: '>= 1.105.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 1.105.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 1.9.11')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0', version: '>= 1.9.11')
gnome_compat_dep = dependency('gnome-compat')

gnome_games_deps = [
	glib_dep,
	gtk_dep,
	libglade_dep,
	librsvg_dep,
	cairo_dep,
	libxml_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	gnome_compat_dep,
	x11_dep,
	m_dep,
]

preinstall = find_program('scrollkeeper-preinstall')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')
intltool_merge = find_program('intltool-merge')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOME_ICONDIR', datadir / 'pixmaps')
conf.set_quoted('PACKAGE', 'gnome-games')
conf.set_quoted('PACKAGE_BUGREPORT', 'http://bugzilla.gnome.org/enter_bug.cgi?product=gnome-games')
conf.set_quoted('PACKAGE_NAME', 'gnome-games')
conf.set_quoted('PACKAGE_STRING', 'gnome-games 2.10.2')
conf.set_quoted('PACKAGE_TARNAME', 'gnome-games')
conf.set_quoted('PACKAGE_VERSION', '2.10.2')
conf.set_quoted('VERSION', '2.10.2')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_DLFCN_H', 1)
conf.set('HAVE_GETPWUID', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_INTTYPES_H', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_MEMORY_H', 1)
conf.set('HAVE_NGETTEXT', 1)
conf.set('HAVE_STDBOOL_H', 1)
conf.set('HAVE_STDINT_H', 1)
conf.set('HAVE_STDLIB_H', 1)
conf.set('HAVE_STRINGS_H', 1)
conf.set('HAVE_STRING_H', 1)
conf.set('HAVE_SYS_DIR_H', 1)
conf.set('HAVE_SYS_STAT_H', 1)
conf.set('HAVE_SYS_TYPES_H', 1)
conf.set('HAVE_UNISTD_H', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')

subdir('libgames-support')
subdir('aisleriot')
subdir('blackjack')
subdir('gataxx')
subdir('glines')
subdir('gnect')
subdir('gnibbles')
subdir('gnobots2')
subdir('gnome-stones')
subdir('gnometris')
subdir('gnomine')
subdir('gnotravex')
subdir('gnotski')
subdir('gtali')
subdir('iagno')
subdir('mahjongg')
subdir('same-gnome')
subdir('po')
subdir('tests')
