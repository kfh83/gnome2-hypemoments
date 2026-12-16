project('gedit', 'c',
	version: '2.10.5',
	meson_version: '>= 1.3.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gedit'
gedit_major = '2.10'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
mandir = prefix / get_option('mandir')
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0', version: '>= 2.6.0')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.6.0', include_type: 'system')
gtksourceview_dep = dependency('gtksourceview-1.0', version: '>= 1.2.0')
libgnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.6.0')
libglade_dep = dependency('libglade-2.0', version: '>= 2.4.0')
eel_dep = dependency('eel-2.0', version: '>= 2.6.0')
libgnomeprintui_dep = dependency('libgnomeprintui-2.2', version: '>= 2.6.0')
libbonobo_dep = dependency('libbonobo-2.0')
bonobo_activation_dep = dependency('bonobo-activation-2.0')
orbit_dep = dependency('ORBit-2.0')
x11_dep = dependency('x11')
popt_dep = cc.find_library('popt')
aspell_dep = cc.find_library('aspell', required: false)
if not aspell_dep.found()
	aspell_dep = cc.find_library('pspell', required: false)
endif
have_spell = aspell_dep.found() and cc.has_header('pspell/pspell.h')

gedit_deps = [
	glib_dep,
	gtk_dep,
	gtksourceview_dep,
	libgnomeui_dep,
	libglade_dep,
	eel_dep,
	libgnomeprintui_dep,
	libbonobo_dep,
	bonobo_activation_dep,
	orbit_dep,
	x11_dep,
	popt_dep,
]

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('PACKAGE', 'gedit')
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('GEDIT_DATA_DIR', datadir / 'gedit')
config.set_quoted('PIXMAPS_DIR', datadir / 'gedit/pixmaps')
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

intltool_merge = find_program('intltool-merge')
gconftool = find_program('gconftool-2')
orbit_idl = find_program('orbit-idl-2')
libbonobo_idl = libbonobo_dep.get_variable('idldir')
bonobo_activation_idl = bonobo_activation_dep.get_variable('idldir')
tools_dir = meson.project_source_root() / '../../../tools'
po_dir = meson.current_source_dir() / 'po'

subdir('gedit')
subdir('pixmaps')
subdir('plugins')
subdir('data')
subdir('help')
subdir('po')
subdir('tests')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	gconftool.full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
