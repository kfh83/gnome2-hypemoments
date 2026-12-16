project('gnome-panel', 'c',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

fs = import('fs')
gnome = import('gnome')
i18n = import('i18n')
python = import('python').find_installation()
cc = meson.get_compiler('c')

gettext_package = 'gnome-panel-2.0'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
gladedir = datadir / 'gnome/panel/glade'
icondir = datadir / 'icons/hicolor/48x48/apps'
pixmapdir = datadir / 'gnome/panel/pixmaps'
schemadir = sysconfdir / 'gconf/schemas'
serverdir = libdir / 'bonobo/servers'
uidir = datadir / 'gnome-2.0/ui'

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
]
gio_dep = dependency('gio-2.0', version: '>= 2.68')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
x11_dep = dependency('x11')
orbit_dep = dependency('ORBit-2.0', version: '>= 2.4.0')
gconf_dep = dependency('gconf-2.0', version: '>= 2.6.1')
bonoboui_dep = dependency('libbonoboui-2.0', version: '>= 2.1.1')
libglade_dep = dependency('libglade-2.0', version: '>= 2.5.0')
gnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.5.4')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.9.1')
desktop_dep = dependency('gnome-desktop-2.0', version: '>= 2.10.0')
menu_dep = dependency('libgnome-menu', version: '>= 2.9.4.1')
wnck_dep = dependency('libwnck-1.0', version: '>= 2.9.92')
popt_dep = dependency('popt')
ecal_dep = dependency('libecal-1.2', version: '>= 0.0.97', required: get_option('eds'))
intltool_merge = find_program('intltool-merge')
orbit_idl = find_program('orbit-idl-2')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set('HAVE_LIBECAL', ecal_dep.found())
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

# The folders that the GNOME_PROGRAM_STANDARD_PROPERTIES macro names
standard_args = [
	'-DPREFIX="@0@"'.format(prefix),
	'-DSYSCONFDIR="@0@"'.format(sysconfdir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DLIBDIR="@0@"'.format(libdir),
]

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

schemas = []
subdir('idl')
subdir('libpanel-applet')
subdir('gnome-panel')
subdir('applets')
subdir('icons')
subdir('help')
subdir('po')
subdir('tests')

install_man('man/gnome-panel.1')
install_subdir('doc/reference/panel-applet/html', install_dir: datadir / 'gtk-doc/html/panel-applet', strip_directory: true)

# The default setup goes where new panels are copied from, and where the panel looks on the first start. A package that
# installs into a staging folder has to load these files on the user's system itself.
meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: meson.project_source_root() / '../../../tools'),
	find_program('gconftool-2').full_path(), sysconfdir, schemas, files('gnome-panel/panel-compatibility.schemas'),
	'--entries', panel_default_setup, '/',
	'--entries', panel_default_setup, '/apps/panel',
	skip_if_destdir: true,
)
