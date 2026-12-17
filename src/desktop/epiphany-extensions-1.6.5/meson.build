project('epiphany-extensions', 'c', 'cpp',
	version: '1.6.5',
	meson_version: '>= 1.6.0',
	default_options: [
		'buildtype=debugoptimized',
		'c_std=gnu17',
		'cpp_std=gnu++98',
		'warning_level=2',
		'werror=true',
	],
)

cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')
i18n = import('i18n')

epiphany_major = '1.6'
gettext_package = 'epiphany-extensions-' + epiphany_major

prefix = get_option('prefix')
libdir = prefix / get_option('libdir')
datadir = prefix / get_option('datadir')
localedir = prefix / get_option('localedir')
pkgdatadir = datadir / ('epiphany-extensions-' + epiphany_major)

epiphany_dep = dependency('epiphany-1.6', version: '>= 1.6.0')
glib_dep = dependency('glib-2.0', include_type: 'system')
gobject_dep = dependency('gobject-2.0', include_type: 'system')
gmodule_dep = dependency('gmodule-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', include_type: 'system')
libxml_dep = dependency('libxml-2.0', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
gnome_vfs_dep = dependency('gnome-vfs-2.0', include_type: 'system')
gconf_dep = dependency('gconf-2.0', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', include_type: 'system')
libgnomeui_dep = dependency('libgnomeui-2.0', include_type: 'system')
m_dep = cc.find_library('m', required: false)

mozilla_xpcom_dep = dependency('mozilla-xpcom')
mozilla_gtkmozembed_dep = dependency('mozilla-gtkmozembed')
mozilla_include_root = mozilla_gtkmozembed_dep.get_variable('build_includedir', default_value: mozilla_gtkmozembed_dep.get_variable('includedir'))
mozilla_home = mozilla_gtkmozembed_dep.get_variable('libdir')

extensionsdir = libdir / ('epiphany-' + epiphany_major) / 'extensions'
install_rpath = mozilla_home + (prefix in ['/usr', '/usr/local'] ? '' : ':' + libdir)

add_project_arguments(
	cc.get_supported_arguments(['-Wno-unused-parameter']),
	'-fno-strict-aliasing',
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
		'-Wno-non-virtual-dtor',
	]),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'cpp',
)

ext_deps = [
	epiphany_dep,
	glib_dep,
	gobject_dep,
	gmodule_dep,
	gtk_dep,
	libxml_dep,
	libglade_dep,
	gnome_vfs_dep,
	gconf_dep,
	libgnome_dep,
	libgnomeui_dep,
	m_dep,
]

moz_deps = [mozilla_gtkmozembed_dep, mozilla_xpcom_dep]

mozilla_include_subdirs = [
	'caps', 'chardet', 'chrome', 'commandhandler', 'content', 'cookie',
	'docshell', 'dom', 'exthandler', 'find', 'gfx', 'gtkembedmoz',
	'history', 'js', 'jsconsole', 'layout', 'locale', 'mimetype',
	'necko', 'nkcache', 'pipboot', 'pipnss', 'pref', 'shistory',
	'sidebar', 'string', 'uriloader', 'uconv', 'webbrowserpersist',
	'webbrwsr', 'widget', 'windowwatcher', 'xmlextras', 'xpcom',
	'xpconnect',
]

moz_cpp_args = [
	'-isystem', mozilla_include_root,
	'-include', mozilla_include_root / 'mozilla-config.h',
	'-DALLOW_PRIVATE_API',
	'-DSHARE_DIR="@0@"'.format(pkgdatadir),
	'-DEPHY_EXTENSIONS_LOCALEDIR="@0@"'.format(localedir),
]
foreach d : mozilla_include_subdirs
	moz_cpp_args += ['-isystem', mozilla_include_root / d]
endforeach

common_c_args = [
	'-DSHARE_DIR="@0@"'.format(pkgdatadir),
	'-DEPHY_EXTENSIONS_LOCALEDIR="@0@"'.format(localedir),
	'-D_GNU_SOURCE',
]

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
python3 = find_program('python3')
po_dir = meson.current_source_dir() / 'po'

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('LOCALE_DIR', localedir)
conf.set_quoted('EXTENSIONS_DATA_DIR', pkgdatadir)
conf.set_quoted('PACKAGE', 'epiphany-extensions')
conf.set_quoted('PACKAGE_NAME', 'Epiphany Extensions')
conf.set_quoted('PACKAGE_STRING', 'Epiphany Extensions 1.6.5')
conf.set_quoted('PACKAGE_TARNAME', 'epiphany-extensions')
conf.set_quoted('PACKAGE_VERSION', '1.6.5')
conf.set_quoted('VERSION', '1.6.5')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('MOZILLA_INTERNAL_API', 1)
conf.set('MOZ_NSICONTENTPOLICY_VARIANT', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)

top_inc = include_directories('.', 'include')

subdir('extensions')
subdir('po')
