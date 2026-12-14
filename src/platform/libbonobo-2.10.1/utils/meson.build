executable('bonobo-activation-sysconf',
	'bonobo-activation-sysconf.c',
	dependencies: [activation_dep, libxml_dep, popt_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: prefix / get_option('sbindir'),
)
configure_file(
	input: 'bonobo-slay.in',
	output: 'bonobo-slay',
	configuration: paths,
	install_dir: bindir,
	install_mode: 'rwxr-xr-x',
)
