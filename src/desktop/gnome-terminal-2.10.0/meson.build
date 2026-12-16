project('gnome-terminal', 'c',
	version: '2.10.0',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gnome-terminal'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
gladedir = datadir / 'gnome-terminal/glade'
schemadir = sysconfdir / 'gconf/schemas'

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
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
x11_dep = dependency('x11')
gconf_dep = dependency('gconf-2.0', version: '>= 1.1.9')
bonobo_dep = dependency('libbonobo-2.0')
libglade_dep = dependency('libglade-2.0')
gnomeui_dep = dependency('libgnomeui-2.0')
vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.4')
startup_dep = dependency('libstartup-notification-1.0', version: '>= 0.8')
vte_dep = dependency('vte', version: '>= 0.11.10', include_type: 'system')
intltool_merge = find_program('intltool-merge')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

subdir('src')
subdir('help')
subdir('po')
subdir('tests')

custom_target(
	input: configure_file(
		input: 'gnome-terminal.desktop.in',
		output: 'gnome-terminal.desktop.in',
		configuration: {'VERSION': meson.project_version()},
	),
	output: 'gnome-terminal.desktop',
	command: [merge_command, '--desktop-style'],
	env: merge_env,
	install: true,
	install_dir: datadir / 'applications',
)
install_data('gnome-terminal.applications', install_dir: datadir / 'application-registry')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: meson.project_source_root() / '../../../tools'),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
