project('libgtkhtml', 'c',
	version: '2.6.3',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

gnome = import('gnome')
cc = meson.get_compiler('c')

prefix = get_option('prefix')
libdir = prefix / get_option('libdir')
includedir = prefix / get_option('includedir')
headers_dir = 'gtkhtml-2.0/libgtkhtml'
with_display = find_program('with-display', 'with_display.py', dirs: meson.project_source_root() / '../../../tools')

add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	'-fno-strict-aliasing',
	language: 'c',
)

glib_dep = [dependency('glib-2.0', version: '>= 2.68'), dependency('gobject-2.0')]
gtk_dep = dependency('gtk+-2.0', version: '>= 2.24', include_type: 'system')
gail_dep = dependency('gail', version: '>= 1.8', include_type: 'system')
libxml_dep = dependency('libxml-2.0', version: '>= 2.4.16')
math_dep = cc.find_library('m', required: false)
gtkhtml_deps = [glib_dep, gtk_dep, gail_dep, libxml_dep, math_dep]

# Accessibility is on, as the original configure's default was.
config = configuration_data()
config.set('ENABLE_ACCESSIBILITY', 1)
config.set_quoted('PACKAGE', meson.project_name())
config.set_quoted('VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: config)

root_inc = include_directories('.', 'libgtkhtml')

subdir('libgtkhtml')
subdir('tests')

pkg = import('pkgconfig')
pkg.generate(gtkhtml,
	name: 'libgtkhtml',
	description: 'libgtkhtml',
	filebase: 'libgtkhtml-2.0',
	requires: ['gtk+-2.0', 'gdk-pixbuf-2.0', 'libxml-2.0'],
	subdirs: 'gtkhtml-2.0',
)
