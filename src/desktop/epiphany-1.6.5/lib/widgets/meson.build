widgets_inc = include_directories('.')

libephywidgets = static_library('ephywidgets',
	[
		'ephy-location-entry.c',
		'ephy-node-view.c',
		'ephy-search-entry.c',
		'ephy-spinner.c',
		'ephy-tree-model-node.c',
		'ephy-tree-model-sort.c',
		'ephy-zoom-action.c',
		'ephy-zoom-control.c',
	],
	include_directories: [top_inc, lib_inc, egg_inc, widgets_inc],
	c_args: ['-DSHARE_DIR="' + pkgdatadir + '"'],
	dependencies: ephy_deps,
)
