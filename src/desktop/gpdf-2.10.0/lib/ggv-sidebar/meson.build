ggv_sidebar_inc = include_directories('.')

libggv_sidebar = static_library('ggv-sidebar',
	['ggv-document.c'],
	include_directories: [top_inc],
	c_args: ['-DGNOMEICONDIR="@0@"'.format(datadir / 'pixmaps')],
	dependencies: gpdf_deps,
)
