atk_bridge_mod = shared_module('atk-bridge',
	'bridge.c',
	include_directories: [top_inc, include_directories('../libspi')],
	dependencies: [libspi_dep, libbonobo_dep, bonobo_act_dep, orbit_dep, atk_dep, gtk_dep],
	install: true,
	install_dir: libdir / 'gtk-2.0/modules',
	install_rpath: install_rpath,
)
