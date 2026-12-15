cspi_headers = [
	'spi.h',
	'spi-impl.h',
	'spi-listener.h',
	'spi-roletypes.h',
	'spi-statetypes.h',
]

install_headers(cspi_headers, subdir: 'at-spi-1.0/cspi')

cspi_sources = [
	'spi_accessible.c',
	'spi_action.c',
	'spi_application.c',
	'spi_component.c',
	'spi_editabletext.c',
	'spi_event.c',
	'spi_hyperlink.c',
	'spi_hypertext.c',
	'spi_image.c',
	'spi_main.c',
	'spi_registry.c',
	'spi_selection.c',
	'spi_streamablecontent.c',
	'spi_table.c',
	'spi_text.c',
	'spi_value.c',
	'bonobo/cspi-bonobo.c',
	'bonobo/cspi-bonobo-listener.c',
]

libcspi = shared_library('cspi',
	cspi_sources,
	include_directories: [top_inc],
	dependencies: [libspi_dep, libbonobo_dep, atk_dep, x11_dep],
	version: '0.10.6',
	soversion: '0',
	install: true,
	install_rpath: install_rpath,
)

libcspi_dep = declare_dependency(
	link_with: libcspi,
	include_directories: [top_inc],
	dependencies: [libspi_dep],
	variables: {'idldir': meson.project_source_root() / 'idl'},
)

meson.override_dependency('cspi-1.0', libcspi_dep)
