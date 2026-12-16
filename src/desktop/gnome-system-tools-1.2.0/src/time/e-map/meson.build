e_map_marshal = gnome.genmarshal('e-map-marshal',
	sources: 'e-map-marshal.list',
	prefix: 'g_cclosure_user_marshal',
)

libemap = static_library('emap',
	'e-map.c',
	e_map_marshal,
	c_args: gst_c_args + ['-DMAP_DIR="' + pixmapsdir + '"'],
	dependencies: libsetuptool_dep,
)

libemap_dep = declare_dependency(
	link_with: libemap,
	include_directories: include_directories('.'),
	sources: e_map_marshal[1],
)
