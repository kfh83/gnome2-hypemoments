project('epiphany', 'c', 'cpp',
	version: '1.6.5',
	meson_version: '>= 1.3.0',
	default_options: [
		'c_std=gnu17',
		'cpp_std=gnu++98',
		'warning_level=2',
		'werror=true',
	],
)

cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')
i18n = import('i18n')
gnome = import('gnome')
pkgconfig = import('pkgconfig')

add_project_arguments(
	cc.get_supported_arguments(['-Wno-unused-parameter']),
	'-DHAVE_CONFIG_H',
	language: 'c',
)
add_project_arguments(
	cxx.get_supported_arguments([
		'-Wno-unused-parameter',
		'-fno-rtti',
		'-fshort-wchar',
		'-fno-builtin-wcslen',
		'-fno-builtin-wmemchr',
		'-fno-builtin-wmemcmp',
		'-fno-builtin-wmemset',
		'-fno-builtin-wcscmp',
		'-fno-builtin-wcschr',
	]),
	'-DHAVE_CONFIG_H',
	language: 'cpp',
)

epiphany_major = '1.6'
gettext_package = 'epiphany'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
libdir = prefix / get_option('libdir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
sysconfdir = prefix / get_option('sysconfdir')
localedir = prefix / get_option('localedir')
mandir = prefix / get_option('mandir')

pkgdatadir = datadir / 'epiphany'
headerdir = includedir / ('epiphany-' + epiphany_major) / 'epiphany'
extensionsdir = libdir / ('epiphany-' + epiphany_major) / 'extensions'
loaderdir = libdir / ('epiphany-' + epiphany_major) / 'loaders'
serverdir = libdir / 'bonobo/servers'
schemadir = sysconfdir / 'gconf/schemas'
desktopdir = datadir / 'applications'

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gmodule_dep = dependency('gmodule-2.0')
pango_dep = dependency('pango')
gtk_dep = dependency('gtk+-2.0')
libxml_dep = dependency('libxml-2.0')
libxslt_dep = dependency('libxslt')
libgnome_dep = dependency('libgnome-2.0')
libgnomeui_dep = dependency('libgnomeui-2.0')
libglade_dep = dependency('libglade-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
libbonobo_dep = dependency('libbonobo-2.0')
orbit_dep = dependency('ORBit-2.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0')
gconf_dep = dependency('gconf-2.0')
gnome_desktop_dep = dependency('gnome-desktop-2.0')
sn_dep = dependency('libstartup-notification-1.0', required: false)
x11_dep = dependency('x11')
m_dep = cc.find_library('m', required: false)

mozilla_xpcom_dep = dependency('mozilla-xpcom')
mozilla_gtkmozembed_dep = dependency('mozilla-gtkmozembed')
mozilla_include_root = mozilla_gtkmozembed_dep.get_variable('build_includedir', default_value: mozilla_gtkmozembed_dep.get_variable('includedir'))
mozilla_home = mozilla_gtkmozembed_dep.get_variable('libdir')
mozilla_build_home = mozilla_gtkmozembed_dep.get_variable('build_libdir', default_value: mozilla_home)
mozilla_prefix = mozilla_gtkmozembed_dep.get_variable('prefix', default_value: prefix)

install_rpath = mozilla_home + ':' + libdir

ephy_deps = [
	glib_dep, gobject_dep, gmodule_dep, pango_dep, gtk_dep,
	libxml_dep, libxslt_dep, libgnome_dep, libgnomeui_dep,
	libglade_dep, bonobo_activation_dep, libbonobo_dep, orbit_dep,
	gnome_vfs_dep, gnome_vfs_module_dep, gconf_dep, gnome_desktop_dep,
	x11_dep, m_dep,
]
if sn_dep.found()
	ephy_deps += sn_dep
endif

iso_codes_dep = dependency('iso-codes', required: false)

conf = configuration_data()
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOMELOCALEDIR', localedir)
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_MKDTEMP', 1)
conf.set('STDC_HEADERS', 1)
conf.set('ENABLE_FILEPICKER', 1)
conf.set('GTKMOZEMBED_BROKEN_FOCUS', 1)
conf.set('MOZILLA_INTERNAL_API', 1)
conf.set('MOZ_NSICONTENTPOLICY_VARIANT', 1)
conf.set('MOZ_NSIFILEPICKER_NSASTRING_', 1)
conf.set('MOZ_NSIXULCHROMEREGISTRY_SELECTSKIN', 1)
conf.set('MOZ_NSIDOMNSEVENT_GETISTRUSTED', 1)
conf.set('HAVE_MOZILLA_PSM', 1)
conf.set('HAVE_NSIPASSWORD_H', 1)
conf.set_quoted('SHARE_UNINSTALLED_DIR', meson.current_source_dir() / 'data')
if sn_dep.found()
	conf.set('HAVE_STARTUP_NOTIFICATION', 1)
endif
if cc.has_header('X11/XF86keysym.h')
	conf.set('HAVE_X11_XF86KEYSYM_H', 1)
endif
if iso_codes_dep.found()
	conf.set('HAVE_ISO_CODES', 1)
	conf.set_quoted('ISO_CODES_PREFIX', iso_codes_dep.get_variable('prefix', default_value: '/usr'))
endif
foreach h : ['dlfcn.h', 'inttypes.h', 'memory.h', 'stdint.h', 'stdlib.h', 'strings.h', 'string.h', 'sys/stat.h', 'sys/types.h', 'unistd.h']
	if cc.has_header(h)
		conf.set('HAVE_' + h.underscorify().to_upper(), 1)
	endif
endforeach
configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.')
po_dir = meson.current_source_dir() / 'po'

orbit_idl = find_program('orbit-idl-2')
glib_mkenums = find_program('glib-mkenums')
intltool_merge = find_program('intltool-merge')
merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
install_schemas = find_program('install-schemas')
gconftool = find_program('gconftool-2')
preinstall = find_program('scrollkeeper-preinstall')
python3 = find_program('python3')

libbonobo_idldir = libbonobo_dep.get_variable('idldir')
bonobo_activation_idldir = bonobo_activation_dep.get_variable('idldir')

subdir('lib')
subdir('embed')
subdir('src')
subdir('data')
subdir('help')
subdir('po')
subdir('tests')

install_man('doc/epiphany.1')

pkgconfig.generate(
	filebase: 'epiphany-' + epiphany_major,
	name: 'Epiphany Browser',
	description: 'GNOME Web Browser',
	version: meson.project_version(),
	requires: [
		'gtk+-2.0', 'libxml-2.0', 'libgnomeui-2.0', 'bonobo-activation-2.0',
		'ORBit-2.0', 'libglade-2.0', 'gnome-vfs-2.0', 'gnome-vfs-module-2.0', 'gconf-2.0',
	],
	extra_cflags: ['-I${includedir}/epiphany-' + epiphany_major],
	variables: [
		'extensionsdir=' + extensionsdir,
		'loaderdir=' + loaderdir,
	],
)
