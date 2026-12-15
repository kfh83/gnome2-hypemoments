src_inc = include_directories('.')

gconf_marshal = gnome.genmarshal(
	'gconf-marshal',
	sources: 'gconf-marshal.list',
	prefix: 'gconf_marshal',
)

gce_c_args = [
	'-DLOCALEDIR="@0@"'.format(localedir),
	'-DDATADIR="@0@"'.format(datadir),
	'-DGCONF_EDITOR_IMAGEDIR="@0@"'.format(datadir / 'pixmaps/gconf-editor'),
	'-DIMAGEDIR="@0@"'.format(datadir / 'pixmaps'),
]

gce_core_sources = [
	'gconf-bookmarks.c',
	'gconf-bookmarks-dialog.c',
	'gconf-cell-renderer.c',
	'gconf-editor-application.c',
	'gconf-editor-window.c',
	'gconf-key-editor.c',
	'gconf-list-model.c',
	'gconf-stock-icons.c',
	'gconf-tree-model.c',
	'gconf-util.c',
	'gedit-output-window.c',
	'gconf-search.c',
	'gconf-search-dialog.c',
]

libgce = static_library(
	'gce',
	gce_core_sources + gconf_marshal,
	include_directories: [root_inc, src_inc],
	c_args: gce_c_args,
	dependencies: gce_deps,
)

executable(
	'gconf-editor',
	'main.c',
	gconf_marshal[1],
	include_directories: [root_inc, src_inc],
	c_args: gce_c_args,
	link_with: libgce,
	dependencies: gce_deps,
	install: true,
	install_rpath: install_rpath,
)
