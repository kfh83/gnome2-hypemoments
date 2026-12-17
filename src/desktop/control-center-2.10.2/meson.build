project('control-center', 'c',
	version: '2.10.2',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
cc = meson.get_compiler('c')
tools_dir = meson.project_source_root() / '../../../tools'

gettext_package = 'control-center-2.0'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')

pkgdatadir = datadir / gettext_package
gladedir = pkgdatadir / 'interfaces'
pixmapsdir = pkgdatadir / 'pixmaps'
iconsdir = pkgdatadir / 'icons'
schemadir = sysconfdir / 'gconf/schemas'
serverdir = libdir / 'bonobo/servers'
appsdir = datadir / 'applications'
wm_module_dir = libdir / 'window-manager-settings'
vfs_module_dir = libdir / 'gnome-vfs-2.0/modules'
vfs_conf_dir = sysconfdir / 'gnome-vfs-2.0/modules'
vfs_vfolders_dir = datadir / 'gnome/vfolders'
nautilus_ext_dir = libdir / 'nautilus/extensions-1.0'

# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = dependency('glib-2.0')
gobject_dep = dependency('gobject-2.0')
gmodule_dep = dependency('gmodule-2.0')
gio_dep = dependency('gio-2.0')
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
gdk_dep = dependency('gdk-2.0', include_type: 'system')
gdk_pixbuf_dep = dependency('gdk-pixbuf-2.0', include_type: 'system')
gconf_dep = dependency('gconf-2.0')
gnome_dep = dependency('libgnome-2.0', version: '>= 2.2.0')
gnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.2.0', include_type: 'system')
glade_dep = dependency('libglade-2.0', version: '>= 2.0.0', include_type: 'system')
bonobo_dep = dependency('libbonobo-2.0')
bonobo_act_dep = dependency('bonobo-activation-2.0')
bonoboui_dep = dependency('libbonoboui-2.0', include_type: 'system')
orbit_dep = dependency('ORBit-2.0')
gnome_desktop_dep = dependency('gnome-desktop-2.0', version: '>= 2.2.0', include_type: 'system')
gnome_menu_dep = dependency('libgnome-menu', version: '>= 2.9.1')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.2.0')
vfs_module_dep = dependency('gnome-vfs-module-2.0', version: '>= 2.2.0')
metacity_dep = dependency('libmetacity-private')
nautilus_ext_dep = dependency('libnautilus-extension', version: '>= 2.6.0')
xml_dep = dependency('libxml-2.0', include_type: 'system')
xkl_dep = dependency('libxklavier', version: '>= 5.0', include_type: 'system')
xkbfile_dep = dependency('xkbfile')
pulse_dep = dependency('libpulse')
pulse_glib_dep = dependency('libpulse-mainloop-glib')
x11_dep = dependency('x11')
xi_dep = dependency('xi')
xext_dep = dependency('xext')
xrender_dep = dependency('xrender')
xrandr_dep = dependency('xrandr')
xcursor_dep = dependency('xcursor')
xss_dep = dependency('xscrnsaver')
xft_dep = dependency('xft')
fontconfig_dep = dependency('fontconfig')
freetype_dep = dependency('freetype2')
popt_dep = dependency('popt')
math_dep = cc.find_library('m', required: false)

common_deps = [
	gtk_dep,
	gconf_dep,
	gnome_dep,
	gnomeui_dep,
	glade_dep,
	bonobo_dep,
	bonoboui_dep,
	gnome_desktop_dep,
	popt_dep,
	x11_dep,
]

orbit_idl = find_program('orbit-idl-2')
idl_args = [
	'-I', bonobo_dep.get_variable('idldir'),
	'-I', bonobo_act_dep.get_variable('idldir'),
]
intltool_merge = find_program('intltool-merge')
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

config = configuration_data()
config.set('ENABLE_NLS', 1)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('GNOMECC_DATA_DIR', pkgdatadir)
config.set_quoted('PACKAGE', meson.project_name())
config.set_quoted('PREFIX', prefix)
config.set_quoted('VERSION', meson.project_version())
config.set('HAVE_USLEEP', cc.has_function('usleep', prefix: '#include <unistd.h>'))
config.set('HAVE_PUTENV', cc.has_function('putenv', prefix: '#include <stdlib.h>'))
config.set('HAVE_SETENV', cc.has_function('setenv', prefix: '#include <stdlib.h>'))
config.set('HAVE_X11_XLIB_H', 1)
config.set('HAVE_X11_EXTENSIONS_XKB_H', 1)
config.set('HAVE_XFT2', 1)
config.set('HAVE_RANDR', 1)
config.set('HAVE_XCURSOR', 1)
config.set('HAVE_GTK_MULTIHEAD', 1)
config.set('HAVE_PULSE', 1)
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)
in_folder = find_program('in-folder', 'in_folder.py', dirs: tools_dir)
python = find_program('python3')
run_gconf = find_program('run-with-gconfd', required: false)
run_bonobo = find_program('bonobo-run-test', required: false)
if run_gconf.found()
	gconfd = find_program('gconfd-2')
	gconftool = find_program('gconftool-2')
endif
if run_bonobo.found()
	activation_server = find_program('bonobo-activation-server')
endif

schemas = []

subdir('po')
subdir('idl')
subdir('libsounds')
subdir('libbackground')
subdir('libwindow-settings')
subdir('libgswitchit')
subdir('libkbdraw')
subdir('capplets')
subdir('gnome-settings-daemon')
subdir('control-center')
subdir('vfs-methods')
subdir('schemas')
subdir('typing-break')
subdir('tests')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
