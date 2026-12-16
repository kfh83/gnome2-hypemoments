ab_util_marshal = gnome.genmarshal('eab-marshal',
	sources: 'eab-marshal.list',
	prefix: 'eab_marshal',
)

libeabutil = shared_library('eabutil',
	[
		'eab-book-util.c',
	],
	ab_util_marshal,
	shell_idl[0],
	link_with: [libeutil, libemiscwidgets],
	include_directories: [top_inc, shell_inc],
	c_args: [
		'-DPREFIX="' + prefix + '"',
		'-DSYSCONFDIR="' + sysconfdir + '"',
		'-DDATADIR="' + datadir + '"',
		'-DLIBDIR="' + libdir + '"',
		'-DG_LOG_DOMAIN="EBook"',
	],
	dependencies: common_deps,
	install: true,
	install_dir: privlibdir,
	install_rpath: install_rpath,
)
