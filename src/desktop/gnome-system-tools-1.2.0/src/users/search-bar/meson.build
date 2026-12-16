search_bar_marshal = gnome.genmarshal('search-bar-marshal',
	sources: 'search-bar-marshal.list',
	prefix: 'g_cclosure_user_marshal',
)

libsearchbar = static_library('searchbar',
	'search-bar.c',
	search_bar_marshal,
	c_args: gst_c_args,
	dependencies: libsetuptool_dep,
)

libsearchbar_dep = declare_dependency(
	link_with: libsearchbar,
	include_directories: include_directories('.'),
	sources: search_bar_marshal[1],
)
