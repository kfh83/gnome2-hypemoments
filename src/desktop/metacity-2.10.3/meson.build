project('metacity', 'c',
	version: '2.10.3',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
i18n = import('i18n')
cc = meson.get_compiler('c')

gettext_package = 'metacity'

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
libexecdir = prefix / get_option('libexecdir')
localedir = prefix / get_option('localedir')
sysconfdir = prefix / get_option('sysconfdir')
pkgdatadir = datadir / 'metacity'
schemadir = sysconfdir / 'gconf/schemas'
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
tools_dir = meson.project_source_root() / '../../../tools'

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	'-DHAVE_CONFIG_H',
	language: 'c',
)

glib_dep = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gobject-2.0'),
	dependency('gmodule-2.0'),
]
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
pango_dep = dependency('pango', version: '>= 1.2.0')
x11_deps = [
	dependency('x11'),
	dependency('xext'),
	dependency('xinerama'),
	dependency('xrandr'),
	dependency('xrender'),
	dependency('ice'),
	dependency('sm'),
]
gconf_dep = dependency('gconf-2.0', version: '>= 1.2.0')
startup_dep = dependency('libstartup-notification-1.0', version: '>= 0.7')
math_dep = cc.find_library('m', required: false)
metacity_deps = [glib_dep, gtk_dep, pango_dep, x11_deps, gconf_dep, startup_dep, math_dep]
intltool_merge = find_program('intltool-merge')

# The features the original configure found on a current system. Its compositing manager was off unless asked for,
# because it didn't work, and stays out.
config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('VERSION', meson.project_version())
config.set_quoted('PACKAGE', meson.project_name())
config.set('HAVE_BACKTRACE', cc.has_function('backtrace', prefix: '#include <execinfo.h>'))
config.set('HAVE_GCONF', true)
config.set('HAVE_RANDR', true)
config.set('HAVE_RENDER', true)
config.set('HAVE_SHAPE', true)
config.set('HAVE_SM', true)
config.set('HAVE_STARTUP_NOTIFICATION', true)
config.set('HAVE_XFREE_XINERAMA', true)
config.set('HAVE_XINERAMA', true)
config.set('HAVE_XKB', true)
config.set('HAVE_XSYNC', true)
config.set('SIZEOF_VOID_P', cc.sizeof('void *'))
config.set('WITH_VERBOSE_MODE', true)
config.set_quoted('GTK_MODULES_DIR', gtk_dep.get_variable('libdir') / 'gtk-2.0/modules')
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')

# Adds the translations to a file that other programs read.
merge_command = [intltool_merge, '--utf8', '--quiet', '--cache=@PRIVATE_DIR@/cache', meson.current_source_dir() / 'po', '@INPUT@', '@OUTPUT@']
merge_env = {'LC_ALL': 'C.UTF-8'}

subdir('src')
subdir('doc/man')
subdir('po')
subdir('tests')

meson.add_install_script(
	find_program('install-schemas', 'install_schemas.py', dirs: tools_dir),
	find_program('gconftool-2').full_path(), sysconfdir, schemas,
	skip_if_destdir: true,
)
