glade_module = shared_module('bonobo',
	'glade-bonobo.c',
	c_args: '-DG_LOG_DOMAIN="BonoboUI"',
	dependencies: [bonoboui_dep, libglade_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libdir / 'libglade/2.0',
)
