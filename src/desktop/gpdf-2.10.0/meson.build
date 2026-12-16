project('gpdf', 'c', 'cpp',
	version: '2.10.0',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'cpp_std=gnu++14', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')

gettext_package = 'gpdf'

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
add_project_arguments(
	cxx.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'cpp',
)

gtk_dep = dependency('gtk+-2.0', version: '>= 2.5.4', include_type: 'system')
libglade_dep = dependency('libglade-2.0', include_type: 'system')
freetype_dep = dependency('freetype2', include_type: 'system')
x11_dep = dependency('x11', include_type: 'system')
m_dep = cc.find_library('m', required: false)

libgnomeui_dep = dependency('libgnomeui-2.0')
libbonoboui_dep = dependency('libbonoboui-2.0')
libbonobo_dep = dependency('libbonobo-2.0', version: '>= 2.2.1')
gnome_vfs_dep = dependency('gnome-vfs-2.0')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0')
libgnomeprint_dep = dependency('libgnomeprint-2.2', version: '>= 2.5.1')
libgnomeprintui_dep = dependency('libgnomeprintui-2.2')
gconf_dep = dependency('gconf-2.0', version: '>= 2.0.0')

gpdf_deps = [
	gtk_dep,
	libgnomeui_dep,
	libbonoboui_dep,
	libbonobo_dep,
	gnome_vfs_dep,
	gnome_vfs_module_dep,
	libgnomeprint_dep,
	libgnomeprintui_dep,
	libglade_dep,
	gconf_dep,
	freetype_dep,
	x11_dep,
	m_dep,
]

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('PACKAGE', 'gpdf')
conf.set_quoted('PACKAGE_NAME', 'gpdf')
conf.set_quoted('PACKAGE_STRING', 'gpdf 2.10.0')
conf.set_quoted('PACKAGE_TARNAME', 'gpdf')
conf.set_quoted('PACKAGE_VERSION', '2.10.0')
conf.set_quoted('SYSTEM_XPDFRC', sysconfdir / 'xpdfrc')
conf.set_quoted('VERSION', '2.10.0')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_DIRENT_H', 1)
conf.set('HAVE_FREETYPE_217_OR_OLDER', 0)
conf.set('HAVE_FSEEKO', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_MKSTEMP', 1)
conf.set('HAVE_MKSTEMPS', 1)
conf.set('HAVE_POPEN', 1)
conf.set('HAVE_REWINDDIR', 1)
conf.set('HAVE_STRINGS_H', 1)
conf.set('HAVE_SYS_SELECT_H', 1)
conf.set('MULTITHREADED', 1)
conf.set('STDC_HEADERS', 1)
conf.set('TEXTOUT_WORD_LIST', 1)

configure_file(input: 'aconf.h.meson', output: 'aconf.h', configuration: conf)
top_inc = include_directories('.')

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')

i18n.merge_file(
	input: 'gpdf.desktop.in',
	output: 'gpdf.desktop',
	type: 'desktop',
	po_dir: 'po',
	install: true,
	install_dir: datadir / 'applications',
)

configure_file(
	input: 'gpdf.keys.in',
	output: 'gpdf.keys',
	copy: true,
	install: true,
	install_dir: datadir / 'mime-info',
)

install_data('gpdf.applications', install_dir: datadir / 'application-registry')
install_data('gnome-pdf.png', install_dir: datadir / 'pixmaps')

configure_file(
	input: 'gpdf.schemas.in',
	output: 'gpdf.schemas',
	copy: true,
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	find_program('install-schemas'),
	find_program('gconftool-2').full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/gpdf.schemas',
	skip_if_destdir: true,
)

subdir('goo')
subdir('fofi')
subdir('splash')
subdir('lib/ggv-sidebar')
subdir('xpdf')
subdir('shell')
subdir('help')
subdir('po')
subdir('tests')
