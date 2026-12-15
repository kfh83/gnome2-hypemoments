project('eel', 'c',
	version: '2.10.1',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
cc = meson.get_compiler('c')

gettext_package = 'eel-2.0'
version = meson.project_version().split('.')
major = version[0]
minor = version[1]
micro = version[2]

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
includedir = prefix / get_option('includedir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
# Installed files in a private prefix name the folder of their libraries, which the dynamic linker doesn't search.
install_rpath = prefix in ['/usr', '/usr/local'] ? '' : libdir
tools_dir = meson.project_source_root() / '../../../tools'
with_display = find_program('with-display', 'with_display.py', dirs: tools_dir)

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	language: 'c',
)

vfs_dep = dependency('gnome-vfs-2.0', version: '>= 2.9.1')

# What the public headers include
eel_deps = [
	dependency('gail', include_type: 'system'),
	dependency('gconf-2.0', version: '>= 1.1.11'),
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gmodule-2.0'),
	vfs_dep,
	dependency('gthread-2.0'),
	dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system'),
	dependency('libart-2.0', version: '>= 2.3.8', include_type: 'system'),
	dependency('libglade-2.0', version: '>= 2.0.0'),
	dependency('libgnome-2.0', version: '>= 2.0'),
	dependency('libgnomeui-2.0', version: '>= 2.7.92'),
	dependency('libxml-2.0', version: '>= 2.4.7', include_type: 'system'),
]
private_deps = [
	dependency('gnome-desktop-2.0', version: '>= 2.1.4'),
	dependency('gnome-vfs-module-2.0', version: '>= 2.9.1'),
	dependency('libgnome-menu', version: '>= 2.9.1'),
	dependency('x11'),
	dependency('xrender'),
	cc.find_library('m'),
]

config = configuration_data()
config.set('ENABLE_NLS', true)
config.set_quoted('GETTEXT_PACKAGE', gettext_package)
config.set_quoted('GNOME_EXPLICIT_TRANSLATION_DOMAIN', gettext_package)
config.set_quoted('GNOMELOCALEDIR', localedir)
config.set_quoted('VERSION', meson.project_version())
config.set('HAVE_RENDER', true)
config.set('HAVE_STRFTIME_EXTENSION', cc.run('''
	#include <string.h>
	#include <time.h>
	int main (void)
	{
		char buf[100];
		struct tm tm = {0};
		tm.tm_year = 99;
		return !(strftime (buf, sizeof buf, "%EY", &tm) == 4 && strcmp (buf, "1999") == 0);
	}''', name: 'strftime with %E and %O').returncode() == 0)
configure_file(output: 'config.h', configuration: config)
root_inc = include_directories('.')
eel_inc = include_directories('.', 'eel')

# Tests use the gnome-vfs modules of the build they link against
test_env = {
	'LC_ALL': 'C.UTF-8',
	'GNOME_VFS_MODULE_PATH': vfs_dep.get_variable('modules', default_value: ''),
	'GNOME_VFS_MODULE_CONFIG_PATH': vfs_dep.get_variable('module_config', default_value: ''),
}

subdir('eel')
subdir('test')
subdir('tests')
subdir('po')
