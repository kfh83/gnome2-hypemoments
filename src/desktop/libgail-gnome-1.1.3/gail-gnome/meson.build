gail_gnome_sources = [
	'bonobo-control-accessible.c',
	'bonobo-control-frame-accessible.c',
	'bonobo_plug_atk_object.c',
	'bonobo_plug_atk_object_factory.c',
	'bonobo_socket_atk_object.c',
	'bonobo_socket_atk_object_factory.c',
	'panel-applet-atk-object-factory.c',
	'panel-applet-atk-object.c',
	'bonobo-accessibility-init.c',
]

gail_gnome_mod = shared_module('gail-gnome',
	gail_gnome_sources,
	include_directories: [top_inc],
	dependencies: gail_gnome_deps,
	install: true,
	install_dir: libdir / 'gtk-2.0/modules',
	install_rpath: install_rpath,
)
