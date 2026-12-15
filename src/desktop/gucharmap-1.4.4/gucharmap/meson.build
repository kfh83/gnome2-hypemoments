marshal = gnome.genmarshal('gucharmap-marshal',
	sources: 'gucharmap-marshal.list',
	prefix: 'gucharmap_marshal',
)

libgucharmap_headers = [
	'gucharmap.h',
	'gucharmap-charmap.h',
	'gucharmap-table.h',
	'gucharmap-window.h',
	'gucharmap-mini-fontsel.h',
	'gucharmap-unicode-info.h',
	'gucharmap-codepoint-list.h',
	'gucharmap-script-codepoint-list.h',
	'gucharmap-block-chapters.h',
	'gucharmap-chapters.h',
	'gucharmap-script-chapters.h',
	'gucharmap-search-dialog.h',
]

install_headers(libgucharmap_headers, subdir: 'gucharmap')

gucharmap_cflags = [
	'-DDATADIR="@0@"'.format(datadir),
	'-DLOCALEDIR="@0@"'.format(localedir),
	'-DICON_PATH="@0@"'.format(datadir / 'pixmaps/gucharmap.png'),
]

libgucharmap = shared_library('gucharmap',
	[
		marshal,
		'gucharmap-intl.c',
		'chartable_accessible.c',
		'charcell_accessible.c',
		'gucharmap-charmap.c',
		'gucharmap-mini-fontsel.c',
		'gucharmap-table.c',
		'gucharmap-unicode-info.c',
		'gucharmap-window.c',
		'gucharmap-codepoint-list.c',
		'gucharmap-script-codepoint-list.c',
		'gucharmap-chapters.c',
		'gucharmap-block-chapters.c',
		'gucharmap-script-chapters.c',
		'gucharmap-search-dialog.c',
	],
	include_directories: [top_inc],
	c_args: gucharmap_cflags,
	dependencies: [gtk_dep, gobject_dep, libgnome_dep, libgnomeui_dep],
	version: '4.0.4',
	soversion: '4',
	install: true,
	install_rpath: install_rpath,
)

libgucharmap_dep = declare_dependency(
	link_with: libgucharmap,
	include_directories: [top_inc],
	dependencies: [gtk_dep, gobject_dep, libgnome_dep, libgnomeui_dep],
)

meson.override_dependency('gucharmap', libgucharmap_dep)

pkgconfig.generate(libgucharmap,
	name: 'gucharmap',
	description: 'GTK+ Unicode Character Map',
	filebase: 'gucharmap',
	requires: ['gtk+-2.0', 'glib-2.0', 'libgnomeui-2.0', 'libgnome-2.0'],
)

executable('gucharmap',
	'main.c',
	include_directories: [top_inc],
	c_args: gucharmap_cflags,
	dependencies: [libgucharmap_dep],
	install: true,
	install_rpath: install_rpath,
)

install_symlink('charmap',
	pointing_to: 'gucharmap',
	install_dir: get_option('bindir'),
)
install_symlink('gnome-character-map',
	pointing_to: 'gucharmap',
	install_dir: get_option('bindir'),
)
