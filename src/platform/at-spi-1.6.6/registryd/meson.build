registryd_sources = [
	'desktop.c',
	'deviceeventcontroller.c',
	'registry-main.c',
	'registry.c',
	'ucs2keysym.c',
]

at_spi_registryd = executable('at-spi-registryd',
	registryd_sources,
	include_directories: [top_inc, include_directories('../libspi')],
	dependencies: [libspi_dep, libbonobo_dep, atk_dep, gtk_dep, x11_dep, xtst_dep, xext_dep, popt_dep],
	install: true,
	install_dir: libexecdir,
	install_rpath: install_rpath,
)

configure_file(
	input: 'Accessibility_Registry.server.in.in',
	output: 'Accessibility_Registry.server',
	configuration: {
		'REGISTRYD_PATH': libexecdir,
	},
	install_dir: libdir / 'bonobo/servers',
)
