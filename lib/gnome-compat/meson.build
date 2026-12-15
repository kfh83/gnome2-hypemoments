project('gnome-compat', 'c',
	version: '1.0.0',
	meson_version: '>= 1.6.0',
	default_options: ['buildtype=debugoptimized', 'c_std=gnu17', 'warning_level=2', 'werror=true'],
)

cc = meson.get_compiler('c')
add_project_arguments(
	cc.get_supported_arguments('-Wmissing-declarations', '-Wmissing-prototypes', '-Wno-unused-parameter'),
	language: 'c',
)

compat_deps = [
	dependency('glib-2.0', version: '>= 2.68'),
	dependency('gio-2.0'),
	dependency('gdk-pixbuf-2.0'),
	dependency('librsvg-2.0', version: '>= 2.52'),
	dependency('cairo'),
	cc.find_library('m', required: false),
]

# Static and not installed: each program carries its own copy, so nothing can clash with system packages.
compat_lib = static_library('gnome-compat',
	'gnome-compat/bookmarks-file.c',
	'gnome-compat/svg-pixbuf.c',
	dependencies: compat_deps,
	pic: true,
)
compat_dep = declare_dependency(
	link_with: compat_lib,
	include_directories: include_directories('.'),
	dependencies: compat_deps,
)
meson.override_dependency('gnome-compat', compat_dep)

subdir('tests')
