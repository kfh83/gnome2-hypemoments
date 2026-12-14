foreach name : ['corba-defs', 'iop-defs']
	orbit_headers += custom_target(
		input: files('../../../src/orb/orb-core' / name + '.idl'),
		output: name + '.h',
		command: orb_header_command,
		depend_files: orb_idl_sources,
		install: true,
		install_dir: orbit_includedir / 'orbit/orb-core',
	)
endforeach

orbit_headers += custom_target(
	input: files('../../../src/orb/orb-core/orbit-interface.idl'),
	output: 'orbit-interface.h',
	command: orbit_idl_command + [
		'@INPUT@', '@OUTPUT@', '--', idl_inc,
		'--noskels', '--nodefskels', '--nostubs', '--noidata', '--nocommon',
	],
	install: true,
	install_dir: orbit_includedir / 'orbit/orb-core',
)

install_headers(
	'allocators.h',
	'corba-any-type.h',
	'corba-any.h',
	'corba-context-type.h',
	'corba-context.h',
	'corba-environment-type.h',
	'corba-environment.h',
	'corba-nvlist.h',
	'corba-object-type.h',
	'corba-object.h',
	'corba-orb-type.h',
	'corba-orb.h',
	'corba-pobj.h',
	'corba-policy-type.h',
	'corba-string.h',
	'corba-typecode-type.h',
	'corba-typecode.h',
	'orb-core-types.h',
	'orb-core.h',
	'orb-types.h',
	'orbit-object.h',
	'orbit-small.h',
	install_dir: orbit_includedir / 'orbit/orb-core',
)
