orbit_headers += custom_target(
	input: files('../../../src/orb/poa/poa-defs.idl'),
	output: 'poa-defs.h',
	command: orb_header_command,
	depend_files: orb_idl_sources,
	install: true,
	install_dir: orbit_includedir / 'orbit/poa',
)

install_headers(
	'orbit-adaptor.h',
	'poa-basics.h',
	'poa-policy.h',
	'poa-types.h',
	'poa.h',
	'portableserver-current-type.h',
	'portableserver-poa-type.h',
	install_dir: orbit_includedir / 'orbit/poa',
)
