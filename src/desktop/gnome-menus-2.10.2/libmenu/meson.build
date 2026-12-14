symbols = files('libgnome-menu.map')
libgnome_menu = shared_library('gnome-menu',
	'desktop-entries.c',
	'entry-directories.c',
	'menu-layout.c',
	'menu-tree.c',
	'menu-util.c',
	version: '0.0.0',
	include_directories: root_inc,
	dependencies: [glib_dep, vfs_dep],
	link_args: '-Wl,--version-script=' + meson.current_source_dir() / 'libgnome-menu.map',
	link_depends: symbols,
	install: true,
	install_rpath: install_rpath,
)
libgnome_menu_dep = declare_dependency(
	include_directories: include_directories('.'),
	link_with: libgnome_menu,
	dependencies: glib_dep,
)
meson.override_dependency('libgnome-menu', libgnome_menu_dep)

install_headers('menu-tree.h', subdir: 'gnome-menus')
import('pkgconfig').generate(libgnome_menu,
	filebase: 'libgnome-menu',
	name: 'libgnome-menu',
	description: 'Desktop Menu Specification Implementation',
	subdirs: 'gnome-menus',
	requires: 'glib-2.0',
)
