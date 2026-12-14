orbit_headers += custom_target(
	input: files('../../../src/orb/dynamic/dynamic-defs.idl'),
	output: 'dynamic-defs.h',
	command: orb_header_command,
	depend_files: orb_idl_sources,
	install: true,
	install_dir: orbit_includedir / 'orbit/dynamic',
)

install_headers('dynamic.h', install_dir: orbit_includedir / 'orbit/dynamic')
