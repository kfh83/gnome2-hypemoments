libmenus = shared_library('menus',
	'gal-view-menus.c',
	include_directories: [top_inc, include_directories('.')],
	c_args: ['-DG_LOG_DOMAIN="menus"'],
	dependencies: common_deps,
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)
