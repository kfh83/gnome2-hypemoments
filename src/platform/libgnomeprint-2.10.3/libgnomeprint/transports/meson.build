transports_dir = gp_modules_dir / 'transports'
gp_transport_modules = []

foreach pair : [
	['gnomeprint-file', 'gp-transport-file.c'],
	['gnomeprint-lpr', 'gp-transport-lpr.c'],
	['gnomeprint-custom', 'gp-transport-custom.c'],
]
	gp_transport_modules += shared_module(pair[0],
		pair[1],
		c_args: ['-DGNOMELOCALEDIR="@0@"'.format(localedir)],
		include_directories: [top_inc],
		link_with: libgnomeprint,
		dependencies: gp_deps,
		install: true,
		install_dir: transports_dir,
		install_rpath: install_rpath,
	)
endforeach
