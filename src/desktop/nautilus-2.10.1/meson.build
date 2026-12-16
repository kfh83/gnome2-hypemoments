project('nautilus', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

i18n = import('i18n')
gnome = import('gnome')
pkgconfig = import('pkgconfig')
cc = meson.get_compiler('c')
tools_dir = meson.project_source_root() / '../../../tools'

gettext_package = 'nautilus'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'nautilus'
gladedir = pkgdatadir / 'glade'
uidir = pkgdatadir / 'ui'
pixmapdir = datadir / 'pixmaps/nautilus'
extensiondir = libdir / 'nautilus/extensions-1.0'
schemadir = sysconfdir / 'gconf/schemas'
serverdir = libdir / 'bonobo/servers'

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gio-2.0'),
	dependency('gobject-2.0'),
	dependency('gmodule-2.0'),
	dependency('gthread-2.0'),
]
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.9.1')
eel_dep = dependency('eel-2.0', version: '>= 2.10.1')
bonobo_dep = [
	dependency('bonobo-activation-2.0', version: '>= 2.1.0'),
	dependency('libbonobo-2.0', version: '>= 2.1.0'),
	dependency('ORBit-2.0', version: '>= 2.4.0'),
]
core_deps = [
	glib_dep,
	gtk_dep,
	vfs_dep,
	eel_dep,
	bonobo_dep,
	dependency('gconf-2.0'),
	dependency('gnome-compat'),
	dependency('gnome-desktop-2.0', version: '>= 2.9.91'),
	dependency('gstreamer-1.0'),
	dependency('libart-2.0', version: '>= 2.3.10', include_type: 'system'),
	dependency('libglade-2.0'),
	dependency('libgnome-2.0', version: '>= 2.1.1'),
	dependency('libgnomeui-2.0', version: '>= 2.6.0'),
	dependency('libstartup-notification-1.0', version: '>= 0.5'),
	dependency('libxml-2.0', version: '>= 2.4.7', include_type: 'system'),
	dependency('pango', version: '>= 1.1.2'),
	dependency('x11'),
]
exif_dep = dependency('libexif', version: '> 0.5.12')
popt_dep = dependency('popt')

orbit_idl = find_program('orbit-idl-2')
idl_args = [
	'-I', dependency('libbonobo-2.0').get_variable('idldir'),
	'-I', dependency('bonobo-activation-2.0').get_variable('idldir'),
]
intltool_merge = find_program('intltool-merge')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('VERSION', meson.project_version())
config.set('HAVE_EXIF', true)
config.set('HAVE_STARTUP_NOTIFICATION', true)
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')
cut_n_paste_inc = include_directories('cut-n-paste-code')

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

# Tests use the gnome-vfs modules of the build they link against
test_env = {
	'LC_ALL': 'C.UTF-8',
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
}
with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)
# Tests run against a private gconfd and activation server, which tools from the GConf and libbonobo source trees
# start.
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

subdir('libnautilus-extension')
subdir('cut-n-paste-code')
subdir('libbackground')
subdir('libnautilus-private')
subdir('src')
subdir('test')
subdir('data')
subdir('icons')
subdir('po')

foreach desktop : [
	'nautilus.desktop.in',
	'nautilus-home.desktop.in',
	'nautilus-computer.desktop.in',
	'nautilus-folder-handler.desktop.in',
	'nautilus-file-management-properties.desktop.in',
]
	custom_target(
		input: desktop,
		output: '@BASENAME@',
		command: [merge_command, '--desktop-style'],
		env: merge_env,
		install: true,
		install_dir: datadir / 'applications',
	)
endforeach

configure_file(
	input: 'org.freedesktop.FileManager1.service.in',
	output: 'org.freedesktop.FileManager1.service',
	configuration: {'BINDIR': bindir},
	install_dir: datadir / 'dbus-1/services',
)

# The settings go where the panel's do. A package that installs into a staging folder has to load these files on the
# user's system itself.
meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
