glade_module = shared_module('gnome',
	'glade-gnome.c',
	c_args: '-DG_LOG_DOMAIN="GnomeUI"',
	dependencies: [gnomeui_dep, libglade_dep],
	install: true,
	install_rpath: install_rpath,
	install_dir: libdir / 'libglade/2.0',
)
