project('gnome-session', 'c',
	version: '2.10.0',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

fs = import('fs')
gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'gnome-session-2.0'

prefix = get_option('prefix')
bindir = prefix / get_option('bindir')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
mandir = prefix / get_option('mandir')
sysconfdir = prefix / get_option('sysconfdir')
defaultdir = datadir / 'gnome'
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
	dependency('gio-2.0'),
]
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
x11_dep = dependency('x11')
xau_dep = dependency('xau')
xrandr_dep = dependency('xrandr')
xt_dep = dependency('xt')
xmu_dep = dependency('xmu')
ice_dep = dependency('ice')
sm_dep = dependency('sm')
gconf_dep = dependency('gconf-2.0', version: '>= 2.6.1')
bonobo_dep = dependency('libbonobo-2.0')
gnome_dep = dependency('libgnome-2.0', version: '>= 2.2.0')
gnomeui_dep = dependency('libgnomeui-2.0', version: '>= 2.2.0')
popt_dep = dependency('popt', required: false)
if not popt_dep.found()
	popt_dep = cc.find_library('popt')
endif
polkit_agent_dep = dependency('polkit-agent-1', required: false, include_type: 'system')
wrap_dep = cc.find_library('wrap', has_headers: 'tcpd.h', required: get_option('tcp_wrappers'))
intltool_merge = find_program('intltool-merge')

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set10('HAVE_HOSTS_ACCESS', wrap_dep.found())
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('GNOME_ICONDIR', datadir / 'pixmaps')
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

subdir('gnome-session')
subdir('smproxy')
subdir('man')
subdir('po')
subdir('tests')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: meson.project_source_root() / '../../../tools'),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
