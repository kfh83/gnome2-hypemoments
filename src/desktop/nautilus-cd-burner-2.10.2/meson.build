project('nautilus-cd-burner', 'c', 'cpp',
	version: '2.10.2',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')

gettext_package = 'nautilus-cd-burner'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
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
	'-fno-exceptions',
	'-fno-rtti',
	'-DHAVE_CONFIG_H',
	language: 'cpp',
)

glib_dep = dependency('glib-2.0', version: '>= 2.4.0', include_type: 'system')
gthread_dep = dependency('gthread-2.0', include_type: 'system')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.5.4', include_type: 'system')
libglade_dep = dependency('libglade-2.0', version: '>= 2.0.0', include_type: 'system')
libgnome_dep = dependency('libgnome-2.0', version: '>= 2.0.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.0.0')
gnome_vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.1.3.1')
gnome_vfs_module_dep = dependency('gnome-vfs-module-2.0', version: '>= 2.1.3.1')
libnautilus_extension_dep = dependency('libnautilus-extension', version: '>= 2.5.5')
eel_dep = dependency('eel-2.0', version: '>= 2.0.0')

conf = configuration_data()
conf.set_quoted('GETTEXT_PACKAGE', gettext_package)
conf.set_quoted('GNOME_EXPLICIT_TRANSLATION_DOMAIN', gettext_package)
conf.set_quoted('GNOMELOCALEDIR', localedir)
conf.set_quoted('PACKAGE', 'nautilus-cd-burner')
conf.set_quoted('PACKAGE_NAME', 'nautilus-cd-burner')
conf.set_quoted('PACKAGE_STRING', 'nautilus-cd-burner 2.10.2')
conf.set_quoted('PACKAGE_TARNAME', 'nautilus-cd-burner')
conf.set_quoted('PACKAGE_VERSION', '2.10.2')
conf.set_quoted('VERSION', '2.10.2')
conf.set('ENABLE_NLS', 1)
conf.set('HAVE_BIND_TEXTDOMAIN_CODESET', 1)
conf.set('HAVE_DCGETTEXT', 1)
conf.set('HAVE_GETTEXT', 1)
conf.set('HAVE_LC_MESSAGES', 1)
conf.set('HAVE_LOCALE_H', 1)
conf.set('HAVE_MKDTEMP', 1)
conf.set('HAVE_NGETTEXT', 1)
conf.set('LIBSTDCXX_HACK', 1)
conf.set('STDC_HEADERS', 1)

configure_file(output: 'config.h', configuration: conf)
top_inc = include_directories('.')

ncb_cflags = [
	'-D_FILE_OFFSET_BITS=64',
	'-D_GNU_SOURCE',
	'-D_LARGEFILE64_SOURCE',
	'-D_REENTRANT',
	'-D_POSIX_PTHREAD_SEMANTICS',
	'-DPREFIX="@0@"'.format(prefix),
	'-DBINDIR="@0@"'.format(bindir),
	'-DLIBEXECDIR="@0@"'.format(libexecdir),
	'-DSHAREDIR="@0@"'.format(datadir),
	'-DDATADIR="@0@"'.format(datadir / 'nautilus-cd-burner'),
]

rec_marshal = gnome.genmarshal('nautilus-burn-recorder-marshal',
	sources: 'cdrecorder-marshal.list',
	prefix: 'nautilus_burn_recorder_marshal',
)

libnautilus_burn_headers = [
	'nautilus-burn-drive.h',
	'nautilus-burn-recorder.h',
	'nautilus-burn-drive-selection.h',
]
install_headers(libnautilus_burn_headers, subdir: 'libnautilus-burn')

libnautilus_burn = shared_library('nautilus-burn',
	[
		'nautilus-burn-drive-selection.c',
		'nautilus-burn-recorder.c',
		'nautilus-burn-drive.c',
		'dvd_plus_rw_utils.cpp',
		rec_marshal,
	],
	include_directories: [top_inc],
	c_args: ncb_cflags,
	cpp_args: ncb_cflags,
	dependencies: [glib_dep, gtk_dep],
	version: '1.0.2',
	soversion: '1',
	install: true,
	install_rpath: install_rpath,
)

libnautilus_burn_dep = declare_dependency(
	link_with: libnautilus_burn,
	include_directories: [top_inc],
	dependencies: [glib_dep, gtk_dep],
)

meson.override_dependency('libnautilus-burn', libnautilus_burn_dep)

pkgconfig.generate(libnautilus_burn,
	name: 'libnautilus-burn',
	description: 'Nautilus Burn Library',
	filebase: 'libnautilus-burn',
	subdirs: 'libnautilus-burn',
	requires: ['glib-2.0', 'gtk+-2.0'],
)

executable('nautilus-cd-burner',
	[
		'nautilus-cd-burner.c',
		'make-iso.c',
	],
	include_directories: [top_inc],
	c_args: ncb_cflags,
	dependencies: [
		libnautilus_burn_dep,
		libgnome_dep,
		gnome_vfs_dep,
		libglade_dep,
		libgnomeui_dep,
	],
	install: true,
	install_rpath: install_rpath,
)

executable('mapping-daemon',
	[
		'mapping-daemon.c',
		'mapping-protocol.c',
	],
	include_directories: [top_inc],
	c_args: ncb_cflags,
	dependencies: [glib_dep, gnome_vfs_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

shared_module('mapping',
	[
		'mapping-method.c',
		'mapping-protocol.c',
	],
	include_directories: [top_inc],
	c_args: ncb_cflags,
	dependencies: [gnome_vfs_dep, gnome_vfs_module_dep],
	install: true,
	install_dir: libdir / 'gnome-vfs-2.0/modules',
	install_rpath: install_rpath,
)

install_data('mapping-modules.conf', install_dir: sysconfdir / 'gnome-vfs-2.0/modules')

shared_module('nautilus-burn-extension',
	'burn-extension.c',
	include_directories: [top_inc],
	c_args: ncb_cflags,
	dependencies: [libnautilus_extension_dep, eel_dep],
	install: true,
	install_dir: libdir / 'nautilus/extensions-1.0',
	install_rpath: install_rpath,
)

install_data(
	'cdburn.glade',
	'cdspin1.png',
	'cdspin2.png',
	'cdspin3.png',
	'cdspin4.png',
	'cdspin5.png',
	'cdspin6.png',
	'cdspin7.png',
	'cdspin8.png',
	install_dir: datadir / 'nautilus-cd-burner',
)

merge_xml = find_program('merge-xml')
msgfmt = find_program('msgfmt')
custom_target(
	input: 'ncb.schemas.in',
	output: 'ncb.schemas',
	command: [merge_xml, msgfmt, meson.project_source_root() / 'po', '@INPUT@', '@OUTPUT@'],
	install: true,
	install_dir: sysconfdir / 'gconf/schemas',
)

meson.add_install_script(
	find_program('install-schemas'),
	find_program('gconftool-2').full_path(),
	sysconfdir,
	sysconfdir / 'gconf/schemas/ncb.schemas',
	skip_if_destdir: true,
)

subdir('po')
subdir('tests')
